#include "host.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <span>

namespace bfrost::editor
{
    namespace
    {
        void Upload(ImTextureData& texture, renderer::Renderer& renderer)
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
    }  // namespace

    Host::Host() : Context(ImGui::CreateContext())
    {
        ImGui::SetCurrentContext(Context);
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
        io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;
    }

    Host::~Host()
    {
        ImGui::DestroyContext(Context);
    }

    void Host::Begin(const application::DebugPointer& pointer, Vec2 screen, f32 seconds)
    {
        ImGui::SetCurrentContext(Context);
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = {std::max(screen.x, 1.0F), std::max(screen.y, 1.0F)};
        io.DeltaTime = std::max(seconds, 0.0001F);
        io.AddMousePosEvent(pointer.IsAvailable ? pointer.At.x : -FLT_MAX,
                            pointer.IsAvailable ? pointer.At.y : -FLT_MAX);
        io.AddMouseButtonEvent(0, pointer.IsAvailable && pointer.IsDown);
        io.AddMouseWheelEvent(0.0F, pointer.IsAvailable ? pointer.Wheel : 0.0F);
        io.AddKeyEvent(ImGuiKey_Backspace, pointer.IsErasing);
        for (const char32_t character : pointer.Typed)
        {
            io.AddInputCharacter(static_cast<unsigned int>(character));
        }

        ImGui::NewFrame();
    }

    bool Host::End(renderer::Renderer& renderer)
    {
        ImGui::Render();
        Paint(*ImGui::GetDrawData(), renderer);
        return ImGui::GetIO().WantCaptureMouse;
    }

    void Host::Paint(const ImDrawData& data, renderer::Renderer& renderer)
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

    void Host::PaintList(const ImDrawList& list, renderer::Renderer& renderer)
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
            renderer.DrawTriangles(static_cast<u32>(command.GetTexID()), std::span{Corners}.subspan(command.VtxOffset),
                                   indices, at, size);
        }
    }

}  // namespace bfrost::editor
