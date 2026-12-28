// Entry point: window, WebGPU setup, world generation and the frame loop, for web and macOS.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#else
#include <SDL3/SDL_metal.h>
#endif

#include "physics/world.hpp"
#include "procedural/terrain.hpp"
#include "render/renderer.hpp"

namespace {

constexpr float kChunkSize = 48.0f;

enum class Mode { Raster, Ray, Path };

// Load knobs, set with --name value (natively) or ?name=value (web).
struct Settings {
    int grid = 14;        // chunks per side
    int resolution = 48;  // quads per chunk side
    int props = 9;        // tree slots per chunk side
    int sides = 7;        // tree cone segments
    int particles = 16384;
    int shadow = 2048;
    int balls = 200;
    int gravity = 18;
    int bounce = 70;  // percent
    int trace = 1280;
    bool liveShadows = false;  // redraw the shadow map every frame
    bool fixedResolution = false;
    Mode mode = Mode::Raster;
};

Settings parse(int argc, char** argv, int& frameLimit, bool& uncapped) {
    Settings s;
    for (int i = 1; i < argc; ++i) {
        const std::string name = argv[i];
        const auto value = [&](int lowest, int highest) {
            return std::clamp(i + 1 < argc ? std::atoi(argv[++i]) : lowest, lowest, highest);
        };
        if (name == "--grid") s.grid = value(2, 32);
        else if (name == "--res") s.resolution = value(8, 192);
        else if (name == "--props") s.props = value(1, 40);
        else if (name == "--sides") s.sides = value(3, 64);
        else if (name == "--particles") s.particles = value(1, 2000000);
        else if (name == "--balls") s.balls = value(0, 5000);
        else if (name == "--gravity") s.gravity = value(0, 100);
        else if (name == "--bounce") s.bounce = value(0, 100);
        else if (name == "--trace") s.trace = value(240, 1920);
        else if (name == "--shadow") s.shadow = value(512, 8192);
        else if (name == "--frames") frameLimit = value(0, 1000000);
        else if (name == "--uncapped") uncapped = true;
        else if (name == "--live-shadows") s.liveShadows = true;
        else if (name == "--fixed") s.fixedResolution = true;
        else if (name == "--ray") s.mode = Mode::Ray;
        else if (name == "--path") s.mode = Mode::Path;
    }
    // Keeps the terrain inside the fixed web heap.
    s.resolution = std::min(s.resolution, 2400 / s.grid);
    return s;
}

std::vector<procedural::Chunk> generateWorld(const Settings& settings, unsigned& threadsUsed) {
    const procedural::TerrainGenerator generator(1337);
    const int grid = settings.grid;
    std::vector<procedural::Chunk> chunks(static_cast<std::size_t>(grid * grid));
    std::atomic<int> next{0};
    const auto work = [&] {
        for (int i = next++; i < grid * grid; i = next++) {
            chunks[i] = generator.chunk(i % grid - grid / 2, i / grid - grid / 2, kChunkSize, settings.resolution,
                                        settings.props);
            if (i > 0) {
                chunks[i].mesh.indices = {};  // every chunk has the same topology
            }
        }
    };
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
    threadsUsed = 1;
    work();
#else
    threadsUsed = std::clamp(std::thread::hardware_concurrency(), 1u, 8u);
    std::vector<std::jthread> workers;
    for (unsigned t = 1; t < threadsUsed; ++t) {
        workers.emplace_back(work);
    }
    work();
    workers.clear();  // joins
#endif
    return chunks;
}

// Lowers the internal resolution when frames are late and raises it again when they are not.
class DynamicResolution {
public:
    bool update(float frameMs) {
        m_sum += frameMs;
        if (++m_frames < 30) {
            return false;
        }
        const float average = m_sum / static_cast<float>(m_frames);
        m_sum = 0.0f;
        m_frames = 0;
        const float before = m_scale;
        if (average > 18.0f) {
            m_scale = std::max(0.5f, m_scale - 0.1f);
        } else if (average < 17.0f) {
            m_scale = std::min(1.0f, m_scale + 0.05f);
        }
        return m_scale != before;
    }
    [[nodiscard]] float scale() const { return m_scale; }

private:
    float m_scale = 1.0f;
    float m_sum = 0.0f;
    int m_frames = 0;
};

struct App {
    SDL_Window* window = nullptr;
    wgpu::Instance instance;
    wgpu::Adapter adapter;
    wgpu::Device device;
    wgpu::Surface surface;
    wgpu::TextureFormat format = wgpu::TextureFormat::BGRA8Unorm;
    std::unique_ptr<render::Renderer> renderer;
    DynamicResolution resolution;
    std::unique_ptr<physics::World> physics;
    std::vector<glm::vec4> balls;
    float physicsDebt = 0.0f;  // simulated time still owed
    float physicsMs = 0.0f;    // cost of the last frame's steps
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint64_t last = 0;
    std::vector<float> frameTimes;
    Settings settings;
    float time = 0.0f;
    float yaw = 0.0f;    // mouse drag
    float pitch = 0.0f;
    Mode mode = Mode::Raster;
    float sinceReport = 0.0f;
    int frameLimit = 0;  // native only: stop after this many frames
    int frames = 0;
    bool uncapped = false;  // native benchmark: no vsync, fixed resolution
    bool running = true;
};

void fail(const char* message) {
    std::fprintf(stderr, "error: %s\n", message);
#ifdef __EMSCRIPTEN__
    EM_ASM({ document.getElementById('status').textContent = UTF8ToString($0); }, message);
#endif
}

void report(App& app, const render::Stats& stats) {
    std::vector<float> sorted = app.frameTimes;
    std::sort(sorted.begin(), sorted.end());
    float sum = 0.0f;
    for (float ms : sorted) {
        sum += ms;
    }
    const float average = sum / static_cast<float>(sorted.size());
    char text[220];
    char mode[80];
    if (app.mode == Mode::Ray) {
        std::snprintf(mode, sizeof(mode), "ray traced");
    } else if (app.mode == Mode::Path) {
        std::snprintf(mode, sizeof(mode), "path traced, %u samples", stats.samples);
    } else {
        std::snprintf(mode, sizeof(mode), "%u triangles | %d particles | %d balls, physics %.1f ms",
                      stats.triangles, app.settings.particles, app.settings.balls, app.physicsMs);
    }
    std::snprintf(text, sizeof(text), "fps %.1f | avg %.2f ms | p95 %.2f ms | %ux%u @ %.2f | %s",
                  1000.0f / average, average, sorted[sorted.size() * 95 / 100], app.width, app.height,
                  app.resolution.scale(), mode);
    std::puts(text);  // on the web this is console.log, which the page traces
    std::fflush(stdout);
#ifdef __EMSCRIPTEN__
    EM_ASM({ document.getElementById('status').textContent = UTF8ToString($0); }, text);
#else
    SDL_SetWindowTitle(app.window, text);
#endif
    app.frameTimes.clear();
}

void frame(App& app) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            app.running = false;
        } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_P && !event.key.repeat) {
            app.mode = static_cast<Mode>((static_cast<int>(app.mode) + 1) % 3);
            app.frameTimes.clear();
            app.sinceReport = 0.0f;
        } else if (event.type == SDL_EVENT_MOUSE_MOTION && (event.motion.state & SDL_BUTTON_LMASK) != 0) {
            app.yaw += event.motion.xrel * 0.005f;
            app.pitch = std::clamp(app.pitch + event.motion.yrel * 0.004f, -0.3f, 1.2f);
        }
    }

    const std::uint64_t now = SDL_GetTicksNS();
    const float frameMs = app.last == 0 ? 16.7f : static_cast<float>(now - app.last) / 1.0e6f;
    app.last = now;

    int width = 0;
    int height = 0;
#ifdef __EMSCRIPTEN__
    double cssWidth = 0;
    double cssHeight = 0;
    emscripten_get_element_css_size("#canvas", &cssWidth, &cssHeight);
    const double ratio = std::min(emscripten_get_device_pixel_ratio(), 2.0);
    width = static_cast<int>(cssWidth * ratio);
    height = static_cast<int>(cssHeight * ratio);
#else
    SDL_GetWindowSizeInPixels(app.window, &width, &height);
#endif
    if (width <= 0 || height <= 0) {
        return;
    }

    const bool resized = static_cast<std::uint32_t>(width) != app.width
                         || static_cast<std::uint32_t>(height) != app.height;
    if (resized) {
        app.width = static_cast<std::uint32_t>(width);
        app.height = static_cast<std::uint32_t>(height);
#ifdef __EMSCRIPTEN__
        emscripten_set_canvas_element_size("#canvas", width, height);
#endif
        wgpu::SurfaceConfiguration config;
        config.device = app.device;
        config.format = app.format;
        config.width = app.width;
        config.height = app.height;
        config.presentMode = app.uncapped ? wgpu::PresentMode::Immediate : wgpu::PresentMode::Fifo;
        app.surface.Configure(&config);
    }
    // Startup stalls and background tabs must not lower the resolution.
    const bool steady = !app.uncapped && !app.settings.fixedResolution && app.mode == Mode::Raster && app.frames > 30 && frameMs < 100.0f;
    if ((steady && app.resolution.update(frameMs)) || resized) {
        app.renderer->resize(app.width, app.height, app.resolution.scale());
    }

    wgpu::SurfaceTexture surfaceTexture;
    app.surface.GetCurrentTexture(&surfaceTexture);
    if (!surfaceTexture.texture) {
        app.width = 0;  // reconfigure on the next frame
        return;
    }

    app.time += std::min(frameMs, 50.0f) / 1000.0f;
    // The path tracer averages frames, so its camera only moves when dragged.
    render::Camera camera;
    const float angle = app.yaw + (app.mode == Mode::Path ? 0.9f : app.time * 0.08f);
    const float radius = app.mode == Mode::Raster ? 95.0f : 44.0f;
    const float lift = (app.mode == Mode::Raster ? 15.0f : 16.0f) + app.pitch * radius;
    camera.target = {0.0f, 12.0f, 0.0f};
    camera.position = {std::cos(angle) * radius, camera.target.y + lift, std::sin(angle) * radius};
    camera.aspect = static_cast<float>(app.width) / static_cast<float>(app.height);

    // Fixed 60 Hz steps, so the simulation does not depend on the frame rate.
    if (app.mode == Mode::Raster) {
        const std::uint64_t start = SDL_GetTicksNS();
        app.physicsDebt = std::min(app.physicsDebt + frameMs / 1000.0f, 4.0f / 60.0f);
        for (; app.physicsDebt >= 1.0f / 60.0f; app.physicsDebt -= 1.0f / 60.0f) {
            app.physics->step(1.0f / 60.0f);
        }
        app.balls.clear();
        for (const physics::Body& body : app.physics->bodies()) {
            app.balls.emplace_back(body.position, body.radius);
        }
        app.renderer->setBalls(app.balls);
        app.physicsMs = static_cast<float>(SDL_GetTicksNS() - start) / 1.0e6f;
    }

    const wgpu::TextureView output = surfaceTexture.texture.CreateView();
    const float delta = std::min(frameMs, 50.0f) / 1000.0f;
    const render::Stats stats = app.mode == Mode::Raster
                                    ? app.renderer->draw(output, camera, app.time, delta)
                                    : app.renderer->trace(output, camera, app.mode == Mode::Path);
#ifndef __EMSCRIPTEN__
    app.surface.Present();
    app.instance.ProcessEvents();
#endif

    if (++app.frames > 30) {
        app.frameTimes.push_back(frameMs);
        app.sinceReport += frameMs;
    }
    if (app.sinceReport >= 2000.0f) {
        app.sinceReport = 0.0f;
        report(app, stats);
    }
    if (app.frameLimit > 0 && app.frames >= app.frameLimit) {
        app.running = false;
    }
}

void start(App& app) {
    wgpu::SurfaceCapabilities capabilities;
    app.surface.GetCapabilities(app.adapter, &capabilities);
    app.format = capabilities.formats[0];
    app.device.GetQueue();

    const std::uint64_t before = SDL_GetTicksNS();
    unsigned threads = 1;
    const std::vector<procedural::Chunk> world = generateWorld(app.settings, threads);
    std::printf("world generated in %.0f ms on %u thread(s)\n",
                static_cast<double>(SDL_GetTicksNS() - before) / 1.0e6, threads);

    app.renderer = std::make_unique<render::Renderer>(
        app.device, app.format,
        render::Options{static_cast<std::uint32_t>(app.settings.particles),
                        static_cast<std::uint32_t>(app.settings.shadow), app.settings.liveShadows,
                        static_cast<std::uint32_t>(app.settings.trace)});
    app.renderer->uploadWorld(world, procedural::treeMesh(app.settings.sides));

    const procedural::TerrainGenerator generator(1337);
    constexpr int kField = render::kFieldSize;
    std::vector<float> field(static_cast<std::size_t>(kField) * kField);
    for (int z = 0; z < kField; ++z) {
        for (int x = 0; x < kField; ++x) {
            const float step = 2.0f * render::kFieldExtent / static_cast<float>(kField - 1);
            field[static_cast<std::size_t>(z) * kField + x] = generator.height(
                static_cast<float>(x) * step - render::kFieldExtent, static_cast<float>(z) * step - render::kFieldExtent);
        }
    }
    app.renderer->uploadHeightfield(field);

    std::vector<physics::Obstacle> trees;
    for (const procedural::Chunk& chunk : world) {
        for (const glm::vec4& tree : chunk.props) {
            trees.push_back({glm::vec3(tree), tree.w * 0.45f, tree.w * 2.0f});
        }
    }
    const physics::Config config{.gravity = static_cast<float>(app.settings.gravity),
                                 .restitution = static_cast<float>(app.settings.bounce) / 100.0f};
    app.physics = std::make_unique<physics::World>(
        config, [generator](float x, float z) { return generator.height(x, z); }, std::move(trees));
    for (int i = 0; i < app.settings.balls; ++i) {
        // A spiral of drops above the middle of the map.
        const float angle = static_cast<float>(i) * 2.399963f;
        const float radius = std::sqrt(static_cast<float>(i)) * 1.8f;
        const float x = std::cos(angle) * std::min(radius, 140.0f);
        const float z = std::sin(angle) * std::min(radius, 140.0f);
        app.physics->add({.position = {x, generator.height(x, z) + 8.0f + static_cast<float>(i % 40), z},
                          .radius = 0.8f + static_cast<float>(i % 7) * 0.15f});
    }

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg([](void* data) { frame(*static_cast<App*>(data)); }, &app, 0, false);
#endif
}

void requestDevice(App& app) {
    wgpu::DeviceDescriptor descriptor;
    descriptor.SetUncapturedErrorCallback(
        [](const wgpu::Device&, wgpu::ErrorType, wgpu::StringView message) {
            std::fprintf(stderr, "webgpu error: %.*s\n", static_cast<int>(message.length), message.data);
        });
    app.adapter.RequestDevice(
        &descriptor, wgpu::CallbackMode::AllowSpontaneous,
        [&app](wgpu::RequestDeviceStatus status, wgpu::Device device, wgpu::StringView) {
            if (status != wgpu::RequestDeviceStatus::Success) {
                fail("This device could not start WebGPU.");
                app.running = false;
                return;
            }
            app.device = std::move(device);
            start(app);
        });
}

}  // namespace

int main(int argc, char** argv) {
    static App app;
    app.settings = parse(argc, argv, app.frameLimit, app.uncapped);
    app.mode = app.settings.mode;
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fail(SDL_GetError());
        return 1;
    }
    app.window = SDL_CreateWindow("web-3d-engine", 1280, 720,
                                  SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (app.window == nullptr) {
        fail(SDL_GetError());
        return 1;
    }
    app.instance = wgpu::CreateInstance(nullptr);

    wgpu::SurfaceDescriptor surfaceDescriptor;
#ifdef __EMSCRIPTEN__
    wgpu::EmscriptenSurfaceSourceCanvasHTMLSelector source;
    source.selector = "#canvas";
#else
    wgpu::SurfaceSourceMetalLayer source;
    const SDL_MetalView view = SDL_Metal_CreateView(app.window);
    source.layer = SDL_Metal_GetLayer(view);
#endif
    surfaceDescriptor.nextInChain = &source;
    app.surface = app.instance.CreateSurface(&surfaceDescriptor);

    wgpu::RequestAdapterOptions options;
    options.compatibleSurface = app.surface;
    options.powerPreference = wgpu::PowerPreference::HighPerformance;
    app.instance.RequestAdapter(
        &options, wgpu::CallbackMode::AllowSpontaneous,
        [](wgpu::RequestAdapterStatus status, wgpu::Adapter adapter, wgpu::StringView) {
            if (status != wgpu::RequestAdapterStatus::Success) {
                fail("This browser or device has no WebGPU support.");
                app.running = false;
                return;
            }
            app.adapter = std::move(adapter);
            requestDevice(app);
        });

#ifndef __EMSCRIPTEN__
    while (app.running && !app.renderer) {
        app.instance.ProcessEvents();
    }
    while (app.running) {
        frame(app);
    }
    app.renderer.reset();
    SDL_DestroyWindow(app.window);
    SDL_Quit();
#endif
    return 0;
}
