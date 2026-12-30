#include "debugPanel.h"

#include <base/version.h>

#include <imgui.h>

#include <algorithm>
#include <string_view>

namespace bfrost::imgui
{
    namespace
    {
        constexpr f32 MARGIN = 16.0F;
        constexpr f32 WIDTH = 320.0F;
        constexpr f32 GRAPH_HEIGHT = 48.0F;
        constexpr f32 GRAPH_MAX_MILLISECONDS = 50.0F;

        void ShowGraphics(const application::DebugReport& report)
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

        void ShowProcess(const application::DebugReport& report)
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

            ImGui::Text("Running for %llu s", static_cast<unsigned long long>(report.UptimeMicroseconds / 1'000'000));
            ImGui::Text("Entities: %u", report.Entities);
            for (const std::string_view part : {VERSION, COMMIT, BUILD_KIND, PLATFORM})
            {
                ImGui::TextUnformatted(part.data(), part.data() + part.size());
                ImGui::SameLine();
            }

            ImGui::NewLine();

            ImGui::TextDisabled("` shows or hides this window");
        }
    }  // namespace

    void DebugPanel::Show(const application::DebugReport& report, f32 scale)
    {
        History[Next] = report.FrameSeconds * 1000.0F;
        Next = (Next + 1) % HISTORY;

        const f32 margin = MARGIN * scale;
        const f32 left = std::max(margin, report.Screen.x - WIDTH * scale - margin);
        ImGui::SetNextWindowPos({left, margin}, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize({WIDTH * scale, 0.0F}, ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Debug"))
        {
            ShowPerformance(report);
            ShowGraphics(report);
            ShowProcess(report);
        }

        ImGui::End();
    }

    void DebugPanel::ShowPerformance(const application::DebugReport& report) const
    {
        ImGui::SeparatorText("Performance");
        const f32 frame = report.FrameSeconds * 1000.0F;
        const f32 build = report.BuildSeconds * 1000.0F;
        const double frameMilliseconds = static_cast<double>(frame);
        ImGui::Text("%.0f FPS, %.2f ms a frame", frame > 0.0F ? 1000.0 / frameMilliseconds : 0.0, frameMilliseconds);
        ImGui::Text("Update and draw %.2f ms (%.0f%%)", static_cast<double>(build),
                    frame > 0.0F ? static_cast<double>(100.0F * build / frame) : 0.0);
        ImGui::Text("Worst of last %d: %.2f ms", static_cast<int>(HISTORY),
                    static_cast<double>(*std::ranges::max_element(History)));
        ImGui::PlotLines("##frames", History.data(), static_cast<int>(HISTORY), static_cast<int>(Next), "ms", 0.0F,
                         GRAPH_MAX_MILLISECONDS, {-1.0F, GRAPH_HEIGHT * ImGui::GetStyle().FontScaleMain});
    }

}  // namespace bfrost::imgui
