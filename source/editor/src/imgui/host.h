#pragma once

#include <application/debugReport.h>

#include <string>
#include <vector>

struct ImGuiContext;
struct ImDrawData;
struct ImDrawList;

namespace bfrost::editor
{

    class Host
    {
    public:
        Host();
        ~Host();

        Host(Host&&) = delete;

        void Begin(const application::DebugPointer& pointer, Vec2 screen, f32 density, f32 seconds);
        bool End(renderer::Renderer& renderer);
        std::string TakeCopied();

    private:
        void Paint(const ImDrawData& data, renderer::Renderer& renderer);
        void PaintList(const ImDrawList& list, renderer::Renderer& renderer);

    private:
        ImGuiContext* Context;
        std::string Copied;
        std::string Pasted;
        std::vector<renderer::Corner> Corners;
    };

}  // namespace bfrost::editor
