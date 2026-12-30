#pragma once

#include <application/debugWindow.h>

#include <vector>

struct ImGuiContext;
struct ImDrawData;
struct ImDrawList;

namespace bfrost::imgui
{

    class Host
    {
    public:
        explicit Host(const application::DebugStyle& style);
        ~Host();

        Host(Host&&) = delete;

        void Begin(const application::DebugPointer& pointer, Vec2 screen, f32 seconds);
        bool End(renderer::Renderer& renderer);

    private:
        void Paint(const ImDrawData& data, renderer::Renderer& renderer);
        void PaintList(const ImDrawList& list, renderer::Renderer& renderer);

    private:
        ImGuiContext* Context;
        std::vector<renderer::Corner> Corners;
    };

}  // namespace bfrost::imgui
