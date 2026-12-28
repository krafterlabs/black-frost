#include "render/renderer.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>

#include <glm/gtc/matrix_access.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shaders.hpp"

namespace render {
namespace {

constexpr auto kHdr = wgpu::TextureFormat::RGBA16Float;
constexpr auto kDepth = wgpu::TextureFormat::Depth24Plus;
constexpr auto kShadowColor = wgpu::TextureFormat::R32Float;
constexpr std::uint32_t kSamples = 4;

struct FrameUniforms {
    glm::mat4 viewProj;
    glm::mat4 lightViewProj;
    glm::vec4 sunDirection;
    glm::vec4 cameraPosition;
    glm::vec4 params;
};

struct ParticleUniforms {
    glm::mat4 viewProj;
    glm::vec4 cameraRight;
    glm::vec4 cameraUp;
    glm::vec4 center;
    glm::vec4 step;
};

struct PostUniforms {
    glm::mat4 inverseViewProj;
    glm::vec4 cameraPosition;
    glm::vec4 sunDirection;
    glm::vec4 params;
};

struct TraceUniforms {
    glm::mat4 inverseViewProj;
    glm::vec4 cameraPosition;
    glm::vec4 sunDirection;
    glm::vec4 params;  // x width, y height, z samples so far, w field half-width
};

struct Particle {
    glm::vec4 positionLife;
    glm::vec4 velocitySeed;
};

wgpu::ShaderModule shader(const wgpu::Device& device, const char* code) {
    wgpu::ShaderSourceWGSL source;
    source.code = code;
    wgpu::ShaderModuleDescriptor descriptor;
    descriptor.nextInChain = &source;
    return device.CreateShaderModule(&descriptor);
}

wgpu::BindGroup bindGroup(const wgpu::Device& device, const wgpu::BindGroupLayout& layout,
                          std::initializer_list<wgpu::BindGroupEntry> entries) {
    wgpu::BindGroupDescriptor descriptor;
    descriptor.layout = layout;
    descriptor.entryCount = entries.size();
    descriptor.entries = entries.begin();
    return device.CreateBindGroup(&descriptor);
}

wgpu::BindGroupEntry bindBuffer(std::uint32_t binding, const wgpu::Buffer& buffer) {
    wgpu::BindGroupEntry entry;
    entry.binding = binding;
    entry.buffer = buffer;
    return entry;
}

wgpu::BindGroupEntry bindTexture(std::uint32_t binding, const wgpu::TextureView& view) {
    wgpu::BindGroupEntry entry;
    entry.binding = binding;
    entry.textureView = view;
    return entry;
}

wgpu::BindGroupEntry bindSampler(std::uint32_t binding, const wgpu::Sampler& sampler) {
    wgpu::BindGroupEntry entry;
    entry.binding = binding;
    entry.sampler = sampler;
    return entry;
}

struct PipelineSpec {
    const char* vertex;
    const char* vertexEntry;
    const char* fragment;
    const char* fragmentEntry;
    wgpu::TextureFormat color;
    std::uint32_t samples = 1;
    bool meshInput = false;
    bool depthTest = false;
    bool depthWrite = false;
    bool additive = false;
    wgpu::CullMode cull = wgpu::CullMode::None;
};

wgpu::RenderPipeline renderPipeline(const wgpu::Device& device, const PipelineSpec& spec) {
    const std::array<wgpu::VertexAttribute, 2> meshAttributes{{
        {.format = wgpu::VertexFormat::Float32x3, .offset = 0, .shaderLocation = 0},
        {.format = wgpu::VertexFormat::Float32x3, .offset = sizeof(glm::vec3), .shaderLocation = 1},
    }};
    const wgpu::VertexAttribute instanceAttribute{
        .format = wgpu::VertexFormat::Float32x4, .offset = 0, .shaderLocation = 2};
    std::array<wgpu::VertexBufferLayout, 2> buffers;
    buffers[0].arrayStride = sizeof(procedural::Vertex);
    buffers[0].stepMode = wgpu::VertexStepMode::Vertex;
    buffers[0].attributeCount = meshAttributes.size();
    buffers[0].attributes = meshAttributes.data();
    buffers[1].arrayStride = sizeof(glm::vec4);
    buffers[1].stepMode = wgpu::VertexStepMode::Instance;
    buffers[1].attributeCount = 1;
    buffers[1].attributes = &instanceAttribute;

    wgpu::BlendState blend;
    blend.color = {.operation = wgpu::BlendOperation::Add,
                   .srcFactor = wgpu::BlendFactor::One,
                   .dstFactor = wgpu::BlendFactor::One};
    blend.alpha = blend.color;

    wgpu::ColorTargetState target;
    target.format = spec.color;
    target.blend = spec.additive ? &blend : nullptr;

    wgpu::FragmentState fragment;
    fragment.module = shader(device, spec.fragment);
    fragment.entryPoint = spec.fragmentEntry;
    fragment.targetCount = 1;
    fragment.targets = &target;

    wgpu::DepthStencilState depth;
    depth.format = kDepth;
    depth.depthWriteEnabled = spec.depthWrite;
    depth.depthCompare = wgpu::CompareFunction::LessEqual;

    wgpu::RenderPipelineDescriptor descriptor;
    descriptor.vertex.module = shader(device, spec.vertex);
    descriptor.vertex.entryPoint = spec.vertexEntry;
    descriptor.vertex.bufferCount = spec.meshInput ? buffers.size() : 0;
    descriptor.vertex.buffers = spec.meshInput ? buffers.data() : nullptr;
    descriptor.primitive.cullMode = spec.cull;
    descriptor.multisample.count = spec.samples;
    descriptor.depthStencil = spec.depthTest ? &depth : nullptr;
    descriptor.fragment = &fragment;
    return device.CreateRenderPipeline(&descriptor);
}

wgpu::TextureView target(const wgpu::Device& device, std::uint32_t width, std::uint32_t height,
                         wgpu::TextureFormat format, std::uint32_t samples = 1) {
    wgpu::TextureDescriptor descriptor;
    descriptor.size = {std::max(width, 1u), std::max(height, 1u), 1};
    descriptor.format = format;
    descriptor.sampleCount = samples;
    descriptor.usage = wgpu::TextureUsage::RenderAttachment;
    if (samples == 1 && format != kDepth) {
        descriptor.usage |= wgpu::TextureUsage::TextureBinding;
    }
    return device.CreateTexture(&descriptor).CreateView();
}

// True when the box is entirely outside one of the frustum planes.
bool outside(const glm::mat4& viewProj, const glm::vec3& lo, const glm::vec3& hi) {
    const glm::vec4 x = glm::row(viewProj, 0);
    const glm::vec4 y = glm::row(viewProj, 1);
    const glm::vec4 z = glm::row(viewProj, 2);
    const glm::vec4 w = glm::row(viewProj, 3);
    for (const glm::vec4& plane : {w + x, w - x, w + y, w - y, z, w - z}) {
        const glm::vec3 farthest(plane.x > 0 ? hi.x : lo.x, plane.y > 0 ? hi.y : lo.y, plane.z > 0 ? hi.z : lo.z);
        if (glm::dot(glm::vec3(plane), farthest) + plane.w < 0.0f) {
            return true;
        }
    }
    return false;
}

}  // namespace

Renderer::Renderer(wgpu::Device device, wgpu::TextureFormat surfaceFormat, const Options& options)
    : m_device(std::move(device)), m_queue(m_device.GetQueue()), m_options(options) {
    createPipelines(surfaceFormat);
}

wgpu::Buffer Renderer::buffer(const void* data, std::size_t size, wgpu::BufferUsage usage) const {
    wgpu::BufferDescriptor descriptor;
    descriptor.size = (size + 3) & ~std::size_t{3};
    descriptor.usage = usage | wgpu::BufferUsage::CopyDst;
    wgpu::Buffer result = m_device.CreateBuffer(&descriptor);
    if (data != nullptr) {
        m_queue.WriteBuffer(result, 0, data, size);
    }
    return result;
}

void Renderer::createPipelines(wgpu::TextureFormat surfaceFormat) {
    const std::uint32_t particleCount = m_options.particles;
    wgpu::SamplerDescriptor sampler;
    sampler.magFilter = wgpu::FilterMode::Linear;
    sampler.minFilter = wgpu::FilterMode::Linear;
    m_sampler = m_device.CreateSampler(&sampler);

    const auto uniform = wgpu::BufferUsage::Uniform;
    m_frameUniforms = buffer(nullptr, sizeof(FrameUniforms), uniform);
    m_particleUniforms = buffer(nullptr, sizeof(ParticleUniforms), uniform);
    m_postUniforms = buffer(nullptr, sizeof(PostUniforms), uniform);
    // Same layout with a threshold of zero: the blur passes after the first keep everything.
    const PostUniforms keepAll{};
    m_bloomUniforms = buffer(&keepAll, sizeof(keepAll), uniform);

    std::vector<Particle> particles(particleCount);
    for (std::uint32_t i = 0; i < particleCount; ++i) {
        particles[i].velocitySeed.w = static_cast<float>(i) * 0.0137f;
    }
    m_particles = buffer(particles.data(), particles.size() * sizeof(Particle), wgpu::BufferUsage::Storage);

    const glm::vec4 identity(0.0f, 0.0f, 0.0f, 1.0f);
    m_identity = buffer(&identity, sizeof(identity), wgpu::BufferUsage::Vertex);

    m_traceUniforms = buffer(nullptr, sizeof(TraceUniforms), uniform);
    wgpu::TextureDescriptor field;
    field.size = {kFieldSize, kFieldSize, 1};
    field.format = wgpu::TextureFormat::R32Float;
    field.usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst;
    m_field = m_device.CreateTexture(&field);
    wgpu::ComputePipelineDescriptor tracer;
    tracer.compute.module = shader(m_device, shaders::path_csMain);
    tracer.compute.entryPoint = "csMain";
    m_tracePipeline = m_device.CreateComputePipeline(&tracer);
    m_presentPipeline = renderPipeline(m_device, {.vertex = shaders::path_vsMain, .vertexEntry = "vsMain",
                                                  .fragment = shaders::path_fsMain, .fragmentEntry = "fsMain",
                                                  .color = surfaceFormat});

    m_shadowPipeline = renderPipeline(m_device, {.vertex = shaders::scene_vsShadow, .vertexEntry = "vsShadow",
                                                 .fragment = shaders::scene_fsShadow, .fragmentEntry = "fsShadow",
                                                 .color = kShadowColor, .meshInput = true, .depthTest = true,
                                                 .depthWrite = true});
    m_scenePipeline = renderPipeline(m_device, {.vertex = shaders::scene_vsMain, .vertexEntry = "vsMain",
                                                .fragment = shaders::scene_fsMain, .fragmentEntry = "fsMain",
                                                .color = kHdr, .samples = kSamples, .meshInput = true,
                                                .depthTest = true, .depthWrite = true});
    m_ballPipeline = renderPipeline(m_device, {.vertex = shaders::scene_vsBall, .vertexEntry = "vsBall",
                                               .fragment = shaders::scene_fsMain, .fragmentEntry = "fsMain",
                                               .color = kHdr, .samples = kSamples, .meshInput = true,
                                               .depthTest = true, .depthWrite = true});
    createSphere(12, 18);
    m_skyPipeline = renderPipeline(m_device, {.vertex = shaders::post_vsMain, .vertexEntry = "vsMain",
                                              .fragment = shaders::post_fsSky, .fragmentEntry = "fsSky",
                                              .color = kHdr, .samples = kSamples, .depthTest = true});
    m_particlePipeline = renderPipeline(m_device, {.vertex = shaders::particles_vsMain, .vertexEntry = "vsMain",
                                                   .fragment = shaders::particles_fsMain, .fragmentEntry = "fsMain",
                                                   .color = kHdr, .samples = kSamples, .depthTest = true,
                                                   .additive = true});
    PipelineSpec post{.vertex = shaders::post_vsMain, .vertexEntry = "vsMain", .fragment = shaders::post_fsDown,
                      .fragmentEntry = "fsDown", .color = kHdr};
    m_brightPipeline = renderPipeline(m_device, post);
    m_downPipeline = renderPipeline(m_device, post);
    post.fragment = shaders::post_fsUp;
    post.fragmentEntry = "fsUp";
    post.additive = true;
    m_upPipeline = renderPipeline(m_device, post);
    post.fragment = shaders::post_fsComposite;
    post.fragmentEntry = "fsComposite";
    post.additive = false;
    post.color = surfaceFormat;
    m_compositePipeline = renderPipeline(m_device, post);

    wgpu::ComputePipelineDescriptor compute;
    compute.compute.module = shader(m_device, shaders::particles_csMain);
    compute.compute.entryPoint = "csMain";
    m_simulatePipeline = m_device.CreateComputePipeline(&compute);

    m_shadowColor = target(m_device, m_options.shadowSize, m_options.shadowSize, kShadowColor);
    m_shadowDepth = target(m_device, m_options.shadowSize, m_options.shadowSize, kDepth);

    m_shadowGroup = bindGroup(m_device, m_shadowPipeline.GetBindGroupLayout(0), {bindBuffer(0, m_frameUniforms)});
    m_sceneGroup = bindGroup(m_device, m_scenePipeline.GetBindGroupLayout(0),
                             {bindBuffer(0, m_frameUniforms), bindTexture(1, m_shadowColor)});
    m_ballGroup = bindGroup(m_device, m_ballPipeline.GetBindGroupLayout(0),
                            {bindBuffer(0, m_frameUniforms), bindTexture(1, m_shadowColor)});
    m_skyGroup = bindGroup(m_device, m_skyPipeline.GetBindGroupLayout(0), {bindBuffer(0, m_postUniforms)});
    m_simulateGroup = bindGroup(m_device, m_simulatePipeline.GetBindGroupLayout(0),
                                {bindBuffer(0, m_particleUniforms), bindBuffer(1, m_particles)});
    m_particleGroup = bindGroup(m_device, m_particlePipeline.GetBindGroupLayout(0),
                                {bindBuffer(0, m_particleUniforms), bindBuffer(2, m_particles)});
}

void Renderer::uploadWorld(const std::vector<procedural::Chunk>& chunks, const procedural::MeshData& tree) {
    const auto vertex = wgpu::BufferUsage::Vertex;
    const auto index = wgpu::BufferUsage::Index;
    for (const procedural::Chunk& source : chunks) {
        GpuChunk chunk;
        chunk.vertices = buffer(source.mesh.vertices.data(),
                                source.mesh.vertices.size() * sizeof(procedural::Vertex), vertex);
        if (m_chunks.empty()) {
            m_terrainIndices = buffer(source.mesh.indices.data(),
                                      source.mesh.indices.size() * sizeof(std::uint32_t), index);
            m_terrainIndexCount = static_cast<std::uint32_t>(source.mesh.indices.size());
        }
        chunk.propCount = static_cast<std::uint32_t>(source.props.size());
        if (chunk.propCount > 0) {
            chunk.props = buffer(source.props.data(), source.props.size() * sizeof(glm::vec4), vertex);
        }
        chunk.minimum = source.minimum;
        chunk.maximum = source.maximum;
        m_chunks.push_back(std::move(chunk));
    }
    m_treeVertices = buffer(tree.vertices.data(), tree.vertices.size() * sizeof(procedural::Vertex), vertex);
    m_treeIndices = buffer(tree.indices.data(), tree.indices.size() * sizeof(std::uint32_t), index);
    m_treeIndexCount = static_cast<std::uint32_t>(tree.indices.size());
    m_shadowViewProj = glm::mat4(0.0f);
}

void Renderer::resize(std::uint32_t width, std::uint32_t height, float scale) {
    const auto w = static_cast<std::uint32_t>(static_cast<float>(width) * scale);
    const auto h = static_cast<std::uint32_t>(static_cast<float>(height) * scale);
    m_sceneMultisampled = target(m_device, w, h, kHdr, kSamples);
    m_sceneDepth = target(m_device, w, h, kDepth, kSamples);
    m_sceneResolved = target(m_device, w, h, kHdr);
    for (int level = 0; level < kBloomLevels; ++level) {
        m_bloom[level] = target(m_device, w >> (level + 1), h >> (level + 1), kHdr);
    }

    // Ray and path tracing work below the screen size when it is larger than traceSize.
    const float fit = std::min(1.0f, static_cast<float>(m_options.traceSize) / static_cast<float>(std::max(width, height)));
    m_traceWidth = std::max(1u, static_cast<std::uint32_t>(static_cast<float>(width) * fit));
    m_traceHeight = std::max(1u, static_cast<std::uint32_t>(static_cast<float>(height) * fit));
    m_traceScale = static_cast<float>(m_traceWidth) / static_cast<float>(width);
    m_accumulation = buffer(nullptr, std::size_t{m_traceWidth} * m_traceHeight * sizeof(glm::vec4),
                            wgpu::BufferUsage::Storage);
    m_samples = 0;
    m_traceGroup = bindGroup(m_device, m_tracePipeline.GetBindGroupLayout(0),
                             {bindBuffer(0, m_traceUniforms), bindBuffer(1, m_accumulation),
                              bindTexture(2, m_field.CreateView())});
    m_presentGroup = bindGroup(m_device, m_presentPipeline.GetBindGroupLayout(0),
                               {bindBuffer(0, m_traceUniforms), bindBuffer(3, m_accumulation)});

    const auto postGroup = [&](const wgpu::RenderPipeline& pipeline, const wgpu::Buffer& uniforms,
                               const wgpu::TextureView& source) {
        return bindGroup(m_device, pipeline.GetBindGroupLayout(0),
                         {bindBuffer(0, uniforms), bindTexture(1, source), bindSampler(2, m_sampler)});
    };
    m_brightGroup = postGroup(m_brightPipeline, m_postUniforms, m_sceneResolved);
    for (int level = 0; level < kBloomLevels - 1; ++level) {
        m_downGroups[level] = postGroup(m_downPipeline, m_bloomUniforms, m_bloom[level]);
        m_upGroups[level] = bindGroup(m_device, m_upPipeline.GetBindGroupLayout(0),
                                      {bindTexture(1, m_bloom[level + 1]), bindSampler(2, m_sampler)});
    }
    m_compositeGroup = bindGroup(m_device, m_compositePipeline.GetBindGroupLayout(0),
                                 {bindTexture(1, m_sceneResolved), bindSampler(2, m_sampler),
                                  bindTexture(3, m_bloom[0])});
}

void Renderer::createSphere(int rings, int segments) {
    std::vector<procedural::Vertex> vertices;
    std::vector<std::uint32_t> indices;
    for (int ring = 0; ring <= rings; ++ring) {
        const float a = 3.14159265f * static_cast<float>(ring) / static_cast<float>(rings);
        for (int segment = 0; segment <= segments; ++segment) {
            const float b = 6.2831853f * static_cast<float>(segment) / static_cast<float>(segments);
            const glm::vec3 p(std::sin(a) * std::cos(b), std::cos(a), std::sin(a) * std::sin(b));
            vertices.push_back({p, p});
        }
    }
    const auto row = static_cast<std::uint32_t>(segments + 1);
    for (std::uint32_t ring = 0; ring < static_cast<std::uint32_t>(rings); ++ring) {
        for (std::uint32_t s = 0; s < static_cast<std::uint32_t>(segments); ++s) {
            const std::uint32_t i = ring * row + s;
            indices.insert(indices.end(), {i, i + 1, i + row, i + 1, i + row + 1, i + row});
        }
    }
    m_ballVertices = buffer(vertices.data(), vertices.size() * sizeof(procedural::Vertex), wgpu::BufferUsage::Vertex);
    m_ballIndices = buffer(indices.data(), indices.size() * sizeof(std::uint32_t), wgpu::BufferUsage::Index);
    m_ballIndexCount = static_cast<std::uint32_t>(indices.size());
}

void Renderer::setBalls(const std::vector<glm::vec4>& balls) {
    m_ballCount = static_cast<std::uint32_t>(balls.size());
    if (m_ballCount == 0) {
        return;
    }
    if (m_ballCount > m_ballCapacity) {
        m_ballCapacity = m_ballCount;
        m_balls = buffer(nullptr, balls.size() * sizeof(glm::vec4), wgpu::BufferUsage::Vertex);
    }
    m_queue.WriteBuffer(m_balls, 0, balls.data(), balls.size() * sizeof(glm::vec4));
}

void Renderer::drawBalls(wgpu::RenderPassEncoder& pass, Stats& stats) const {
    if (m_ballCount == 0) {
        return;
    }
    pass.SetVertexBuffer(0, m_ballVertices);
    pass.SetVertexBuffer(1, m_balls);
    pass.SetIndexBuffer(m_ballIndices, wgpu::IndexFormat::Uint32);
    pass.DrawIndexed(m_ballIndexCount, m_ballCount);
    stats.triangles += m_ballIndexCount / 3 * m_ballCount;
}

void Renderer::uploadHeightfield(const std::vector<float>& heights) {
    wgpu::TexelCopyTextureInfo destination;
    destination.texture = m_field;
    wgpu::TexelCopyBufferLayout layout;
    layout.bytesPerRow = kFieldSize * sizeof(float);
    layout.rowsPerImage = kFieldSize;
    const wgpu::Extent3D extent{kFieldSize, kFieldSize, 1};
    m_queue.WriteTexture(&destination, heights.data(), heights.size() * sizeof(float), &layout, &extent);
}

Stats Renderer::trace(const wgpu::TextureView& output, const Camera& camera, bool path) {
    const glm::mat4 view = glm::lookAtRH(camera.position, camera.target, glm::vec3(0, 1, 0));
    const glm::mat4 viewProj = glm::perspectiveRH_ZO(glm::radians(60.0f), camera.aspect, 0.5f, 1200.0f) * view;
    if (!path || viewProj != m_traceViewProj) {
        m_traceViewProj = viewProj;
        m_samples = 0;
    }
    const glm::vec3 sun = glm::normalize(glm::vec3(-0.6f, 0.28f, -0.5f));
    const TraceUniforms uniforms{glm::inverse(viewProj), glm::vec4(camera.position, path ? 1.0f : 0.0f), glm::vec4(sun, m_traceScale),
                                 glm::vec4(static_cast<float>(m_traceWidth), static_cast<float>(m_traceHeight),
                                           static_cast<float>(m_samples), kFieldExtent)};
    m_queue.WriteBuffer(m_traceUniforms, 0, &uniforms, sizeof(uniforms));

    wgpu::CommandEncoder encoder = m_device.CreateCommandEncoder();
    wgpu::ComputePassEncoder pass = encoder.BeginComputePass();
    pass.SetPipeline(m_tracePipeline);
    pass.SetBindGroup(0, m_traceGroup);
    pass.DispatchWorkgroups((m_traceWidth + 7) / 8, (m_traceHeight + 7) / 8);
    pass.End();
    fullscreen(encoder, output, m_presentPipeline, m_presentGroup, false);
    const wgpu::CommandBuffer commands = encoder.Finish();
    m_queue.Submit(1, &commands);

    Stats stats;
    stats.samples = ++m_samples;
    return stats;
}

void Renderer::drawWorld(wgpu::RenderPassEncoder& pass, const glm::mat4& viewProj, Stats& stats) const {
    for (const GpuChunk& chunk : m_chunks) {
        if (outside(viewProj, chunk.minimum, chunk.maximum)) {
            continue;
        }
        pass.SetVertexBuffer(0, chunk.vertices);
        pass.SetVertexBuffer(1, m_identity);
        pass.SetIndexBuffer(m_terrainIndices, wgpu::IndexFormat::Uint32);
        pass.DrawIndexed(m_terrainIndexCount);
        ++stats.drawnChunks;
        stats.triangles += m_terrainIndexCount / 3;
        if (chunk.propCount > 0) {
            pass.SetVertexBuffer(0, m_treeVertices);
            pass.SetVertexBuffer(1, chunk.props);
            pass.SetIndexBuffer(m_treeIndices, wgpu::IndexFormat::Uint32);
            pass.DrawIndexed(m_treeIndexCount, chunk.propCount);
            stats.triangles += m_treeIndexCount / 3 * chunk.propCount;
        }
    }
}

void Renderer::fullscreen(wgpu::CommandEncoder& encoder, const wgpu::TextureView& view,
                          const wgpu::RenderPipeline& pipeline, const wgpu::BindGroup& group, bool additive) const {
    wgpu::RenderPassColorAttachment color;
    color.view = view;
    color.loadOp = additive ? wgpu::LoadOp::Load : wgpu::LoadOp::Clear;
    color.storeOp = wgpu::StoreOp::Store;
    wgpu::RenderPassDescriptor descriptor;
    descriptor.colorAttachmentCount = 1;
    descriptor.colorAttachments = &color;
    wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&descriptor);
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, group);
    pass.Draw(3);
    pass.End();
}

Stats Renderer::draw(const wgpu::TextureView& output, const Camera& camera, float time, float delta) {
    const glm::mat4 view = glm::lookAtRH(camera.position, camera.target, glm::vec3(0, 1, 0));
    const glm::mat4 viewProj = glm::perspectiveRH_ZO(glm::radians(60.0f), camera.aspect, 0.5f, 1200.0f) * view;
    const glm::vec3 sun = glm::normalize(glm::vec3(-0.6f, 0.28f, -0.5f));
    const glm::vec3 focus(camera.target.x, 0.0f, camera.target.z);
    const glm::mat4 lightViewProj = glm::orthoRH_ZO(-220.0f, 220.0f, -220.0f, 220.0f, 1.0f, 900.0f)
                                    * glm::lookAtRH(focus + sun * 450.0f, focus, glm::vec3(0, 1, 0));

    const FrameUniforms frame{viewProj, lightViewProj, glm::vec4(sun, 0.0f), glm::vec4(camera.position, 1.0f),
                              glm::vec4(time, static_cast<float>(m_options.shadowSize), 0.0f, 0.0f)};
    m_queue.WriteBuffer(m_frameUniforms, 0, &frame, sizeof(frame));
    const ParticleUniforms particleFrame{viewProj, glm::vec4(glm::vec3(glm::row(view, 0)), 0.0f),
                                         glm::vec4(glm::vec3(glm::row(view, 1)), 0.0f),
                                         glm::vec4(0.0f, 4.0f, 0.0f, time), glm::vec4(delta, 0, 0, 0)};
    m_queue.WriteBuffer(m_particleUniforms, 0, &particleFrame, sizeof(particleFrame));
    const PostUniforms post{glm::inverse(viewProj), glm::vec4(camera.position, 1.0f), glm::vec4(sun, 0.0f),
                            glm::vec4(1.2f, time, 0.0f, 0.0f)};
    m_queue.WriteBuffer(m_postUniforms, 0, &post, sizeof(post));

    Stats stats;
    wgpu::CommandEncoder encoder = m_device.CreateCommandEncoder();

    {
        wgpu::ComputePassEncoder pass = encoder.BeginComputePass();
        pass.SetPipeline(m_simulatePipeline);
        pass.SetBindGroup(0, m_simulateGroup);
        pass.DispatchWorkgroups((m_options.particles + 63) / 64);
        pass.End();
    }
    // Sun and world are static, so the shadow map is redrawn only when the light moves.
    if (m_options.liveShadows || m_ballCount > 0 || lightViewProj != m_shadowViewProj) {
        m_shadowViewProj = lightViewProj;
            wgpu::RenderPassColorAttachment color;
            color.view = m_shadowColor;
            color.loadOp = wgpu::LoadOp::Clear;
            color.storeOp = wgpu::StoreOp::Store;
            color.clearValue = {1.0, 0.0, 0.0, 1.0};
            wgpu::RenderPassDepthStencilAttachment depth;
            depth.view = m_shadowDepth;
            depth.depthLoadOp = wgpu::LoadOp::Clear;
            depth.depthStoreOp = wgpu::StoreOp::Discard;
            depth.depthClearValue = 1.0f;
            wgpu::RenderPassDescriptor descriptor;
            descriptor.colorAttachmentCount = 1;
            descriptor.colorAttachments = &color;
            descriptor.depthStencilAttachment = &depth;
            wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&descriptor);
            pass.SetPipeline(m_shadowPipeline);
            pass.SetBindGroup(0, m_shadowGroup);
            Stats shadowStats;
            drawWorld(pass, lightViewProj, shadowStats);
            drawBalls(pass, shadowStats);
            pass.End();
    }
    {
        wgpu::RenderPassColorAttachment color;
        color.view = m_sceneMultisampled;
        color.resolveTarget = m_sceneResolved;
        color.loadOp = wgpu::LoadOp::Clear;
        color.storeOp = wgpu::StoreOp::Discard;
        wgpu::RenderPassDepthStencilAttachment depth;
        depth.view = m_sceneDepth;
        depth.depthLoadOp = wgpu::LoadOp::Clear;
        depth.depthStoreOp = wgpu::StoreOp::Discard;
        depth.depthClearValue = 1.0f;
        wgpu::RenderPassDescriptor descriptor;
        descriptor.colorAttachmentCount = 1;
        descriptor.colorAttachments = &color;
        descriptor.depthStencilAttachment = &depth;
        wgpu::RenderPassEncoder pass = encoder.BeginRenderPass(&descriptor);
        pass.SetPipeline(m_scenePipeline);
        pass.SetBindGroup(0, m_sceneGroup);
        drawWorld(pass, viewProj, stats);
        pass.SetPipeline(m_ballPipeline);
        pass.SetBindGroup(0, m_ballGroup);
        drawBalls(pass, stats);
        // The sky goes after the world, so hidden sky pixels are never shaded.
        pass.SetPipeline(m_skyPipeline);
        pass.SetBindGroup(0, m_skyGroup);
        pass.Draw(3);
        pass.SetPipeline(m_particlePipeline);
        pass.SetBindGroup(0, m_particleGroup);
        pass.Draw(6, m_options.particles);
        pass.End();
    }

    fullscreen(encoder, m_bloom[0], m_brightPipeline, m_brightGroup, false);
    for (int level = 0; level < kBloomLevels - 1; ++level) {
        fullscreen(encoder, m_bloom[level + 1], m_downPipeline, m_downGroups[level], false);
    }
    for (int level = kBloomLevels - 2; level >= 0; --level) {
        fullscreen(encoder, m_bloom[level], m_upPipeline, m_upGroups[level], true);
    }
    fullscreen(encoder, output, m_compositePipeline, m_compositeGroup, false);

    const wgpu::CommandBuffer commands = encoder.Finish();
    m_queue.Submit(1, &commands);
    return stats;
}

}  // namespace render
