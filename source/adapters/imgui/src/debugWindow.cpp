#include <application/debugWindow.h>
#include <base/version.h>

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <span>
#include <string_view>
#include <vector>

namespace bfrost::imgui
{
    namespace
    {
        constexpr usize HISTORY = 240;
        constexpr f32 GRAPH_MAX_MILLISECONDS = 50.0F;
        constexpr f32 MARGIN = 16.0F;
        constexpr ImVec2 FIRST_SIZE{320.0F, 0.0F};

        class ImguiWindow final : public application::DebugWindow
        {
        public:
            ImguiWindow() : Context(ImGui::CreateContext())
            {
                ImGui::SetCurrentContext(Context);
                ImGuiIO& io = ImGui::GetIO();
                io.IniFilename = nullptr;
                io.LogFilename = nullptr;
                io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
            }

            ~ImguiWindow() override
            {
                ImGui::DestroyContext(Context);
            }

            bool Draw(const application::DebugReport& report, const application::DebugPointer& pointer,
                      renderer::Renderer& renderer) override
            {
                ImGui::SetCurrentContext(Context);
                Feed(report, pointer);
                ImGui::NewFrame();
                Show(report);
                ImGui::Render();
                Paint(*ImGui::GetDrawData(), renderer);
                return ImGui::GetIO().WantCaptureMouse;
            }

        private:
            void Feed(const application::DebugReport& report, const application::DebugPointer& pointer)
            {
                ImGuiIO& io = ImGui::GetIO();
                io.DisplaySize = {std::max(report.Screen.x, 1.0F), std::max(report.Screen.y, 1.0F)};
                io.DeltaTime = std::max(report.FrameSeconds, 0.0001F);
                io.AddMousePosEvent(pointer.IsAvailable ? pointer.At.x : -FLT_MAX,
                                    pointer.IsAvailable ? pointer.At.y : -FLT_MAX);
                io.AddMouseButtonEvent(0, pointer.IsAvailable && pointer.IsDown);
                io.AddMouseWheelEvent(0.0F, pointer.IsAvailable ? pointer.Wheel : 0.0F);
                History[Next] = report.FrameSeconds * 1000.0F;
                Next = (Next + 1) % HISTORY;
            }

            void Show(const application::DebugReport& report)
            {
                const f32 left = std::max(MARGIN, report.Screen.x - FIRST_SIZE.x - MARGIN);
                ImGui::SetNextWindowPos({left, MARGIN}, ImGuiCond_FirstUseEver);
                ImGui::SetNextWindowSize(FIRST_SIZE, ImGuiCond_FirstUseEver);
                if (ImGui::Begin("Debug"))
                {
                    ShowPerformance(report);
                    ShowGraphics(report);
                    ShowProcess(report);
                }

                ImGui::End();
            }

            void ShowPerformance(const application::DebugReport& report)
            {
                ImGui::SeparatorText("Performance");
                const f32 frame = report.FrameSeconds * 1000.0F;
                const f32 build = report.BuildSeconds * 1000.0F;
                const double frameMilliseconds = static_cast<double>(frame);
                ImGui::Text("%.0f FPS, %.2f ms a frame", frame > 0.0F ? 1000.0 / frameMilliseconds : 0.0,
                            frameMilliseconds);
                ImGui::Text("Update and draw %.2f ms (%.0f%%)", static_cast<double>(build),
                            frame > 0.0F ? static_cast<double>(100.0F * build / frame) : 0.0);
                ImGui::Text("Worst of last %d: %.2f ms", static_cast<int>(HISTORY),
                            static_cast<double>(*std::ranges::max_element(History)));
                ImGui::PlotLines("##frames", History.data(), static_cast<int>(HISTORY), static_cast<int>(Next), "ms",
                                 0.0F, GRAPH_MAX_MILLISECONDS, {-1.0F, 48.0F});
            }

            static void ShowGraphics(const application::DebugReport& report)
            {
                ImGui::SeparatorText("Graphics");
                ImGui::Text("%.*s", static_cast<int>(report.Backend.size()), report.Backend.data());
                ImGui::Text("Screen %.0f x %.0f", static_cast<double>(report.Screen.x),
                            static_cast<double>(report.Screen.y));
                ImGui::Text("World: %u meshes, %u boxes", report.Graphics.Meshes, report.Graphics.Boxes);
                ImGui::Text("World triangles: %llu", static_cast<unsigned long long>(report.Graphics.Triangles));
                ImGui::Text("Loaded: %u meshes, %u images", report.Graphics.LoadedMeshes, report.Graphics.LoadedImages);
                ImGui::Text("GPU time: not measured");
                ImGui::Text("Camera %.1f, %.1f, %.1f", static_cast<double>(report.Camera.x),
                            static_cast<double>(report.Camera.y), static_cast<double>(report.Camera.z));
            }

            static void ShowProcess(const application::DebugReport& report)
            {
                ImGui::SeparatorText("Process");
                if (report.PeakMemoryBytes == 0)
                {
                    ImGui::Text("Peak memory: not measured");
                }
                else
                {
                    ImGui::Text("Peak memory %.1f MB", static_cast<double>(report.PeakMemoryBytes) / (1024.0 * 1024.0));
                }

                ImGui::Text("Running for %llu s",
                            static_cast<unsigned long long>(report.UptimeMicroseconds / 1'000'000));
                ImGui::Text("Entities: %u", report.Entities);
                for (const std::string_view part : {VERSION, COMMIT, BUILD_KIND, PLATFORM})
                {
                    ImGui::TextUnformatted(part.data(), part.data() + part.size());
                    ImGui::SameLine();
                }

                ImGui::NewLine();

                ImGui::TextDisabled("` shows or hides this window");
            }

            void Paint(ImDrawData& data, renderer::Renderer& renderer)
            {
                if (data.Textures != nullptr)
                {
                    for (ImTextureData* texture : *data.Textures)
                    {
                        Upload(*texture, renderer);
                    }
                }

                for (const ImDrawList* list : data.CmdLists)
                {
                    PaintList(*list, renderer);
                }
            }

            static void Upload(ImTextureData& texture, renderer::Renderer& renderer)
            {
                const auto image = static_cast<u32>(texture.TexID);
                if (texture.Status == ImTextureStatus_WantCreate || texture.Status == ImTextureStatus_WantUpdates)
                {
                    const std::span<const unsigned char> pixels{texture.Pixels,
                                                                static_cast<usize>(texture.GetSizeInBytes())};
                    const Extent2 size{static_cast<u32>(texture.Width), static_cast<u32>(texture.Height)};
                    texture.SetTexID(renderer.SetPixels(image, size, pixels));
                    texture.SetStatus(ImTextureStatus_OK);
                }
                else if (texture.Status == ImTextureStatus_WantDestroy)
                {
                    renderer.SetPixels(image, {}, {});
                    texture.SetTexID(ImTextureID_Invalid);
                    texture.SetStatus(ImTextureStatus_Destroyed);
                }
            }

            void PaintList(const ImDrawList& list, renderer::Renderer& renderer)
            {
                Corners.clear();
                for (const ImDrawVert& vertex : list.VtxBuffer)
                {
                    const Color tint{static_cast<u8>((vertex.col >> IM_COL32_R_SHIFT) & 0xFFU),
                                     static_cast<u8>((vertex.col >> IM_COL32_G_SHIFT) & 0xFFU),
                                     static_cast<u8>((vertex.col >> IM_COL32_B_SHIFT) & 0xFFU),
                                     static_cast<u8>((vertex.col >> IM_COL32_A_SHIFT) & 0xFFU)};
                    Corners.push_back({{vertex.pos.x, vertex.pos.y}, {vertex.uv.x, vertex.uv.y}, tint});
                }

                for (const ImDrawCmd& command : list.CmdBuffer)
                {
                    const std::span<const u16> indices{list.IdxBuffer.Data + command.IdxOffset, command.ElemCount};
                    const Vec2 at{command.ClipRect.x, command.ClipRect.y};
                    const Vec2 size{command.ClipRect.z - command.ClipRect.x, command.ClipRect.w - command.ClipRect.y};
                    renderer.DrawTriangles(static_cast<u32>(command.GetTexID()),
                                           std::span{Corners}.subspan(command.VtxOffset), indices, at, size);
                }
            }

        private:
            ImGuiContext* Context;
            std::array<f32, HISTORY> History{};
            std::vector<renderer::Corner> Corners;
            usize Next = 0;
        };
    }  // namespace

}  // namespace bfrost::imgui

namespace bfrost::application
{

    std::unique_ptr<DebugWindow> DebugWindow::Create()
    {
        return std::make_unique<imgui::ImguiWindow>();
    }

}  // namespace bfrost::application
