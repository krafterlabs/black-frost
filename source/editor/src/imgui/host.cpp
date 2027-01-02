#include "host.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <span>
#include <utility>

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

        void AddKeys(ImGuiIO& io, const application::DebugPointer& pointer)
        {
            using application::TextKey;
            constexpr std::array<std::pair<ImGuiKey, application::TextKey>, 13> keys{
                {{ImGuiKey_LeftArrow, TextKey::Left},
                 {ImGuiKey_RightArrow, TextKey::Right},
                 {ImGuiKey_Home, TextKey::Home},
                 {ImGuiKey_End, TextKey::End},
                 {ImGuiKey_Delete, TextKey::Delete},
                 {ImGuiKey_Enter, TextKey::Enter},
                 {ImGuiKey_Escape, TextKey::Escape},
                 {ImGuiKey_Tab, TextKey::Tab},
                 {ImGuiKey_A, TextKey::SelectAll},
                 {ImGuiKey_C, TextKey::Copy},
                 {ImGuiKey_V, TextKey::Paste},
                 {ImGuiKey_X, TextKey::Cut},
                 {ImGuiKey_Z, TextKey::Undo}}};
            io.AddKeyEvent(io.ConfigMacOSXBehaviors ? ImGuiMod_Super : ImGuiMod_Ctrl, pointer.IsCommandDown);
            io.AddKeyEvent(ImGuiMod_Shift, pointer.IsShiftDown);
            for (const auto& [key, text] : keys)
            {
                io.AddKeyEvent(key, (pointer.TextKeys & application::BitOf(text)) != 0);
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
        ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
        platform.Platform_ClipboardUserData = this;
        platform.Platform_GetClipboardTextFn = [](ImGuiContext*)
        {
            return static_cast<Host*>(ImGui::GetPlatformIO().Platform_ClipboardUserData)->Pasted.c_str();
        };

        platform.Platform_SetClipboardTextFn = [](ImGuiContext*, const char* text)
        {
            Host& host = *static_cast<Host*>(ImGui::GetPlatformIO().Platform_ClipboardUserData);
            host.Copied = text;
            host.Pasted = text;
        };
    }

    Host::~Host()
    {
        ImGui::DestroyContext(Context);
    }

    void Host::Begin(const application::DebugPointer& pointer, Vec2 screen, f32 density, f32 seconds)
    {
        ImGui::SetCurrentContext(Context);
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = {std::max(screen.x, 1.0F), std::max(screen.y, 1.0F)};
        io.DisplayFramebufferScale = {std::max(density, 1.0F), std::max(density, 1.0F)};
        io.DeltaTime = std::max(seconds, 0.0001F);
        io.AddMousePosEvent(pointer.IsAvailable ? pointer.At.x : -FLT_MAX,
                            pointer.IsAvailable ? pointer.At.y : -FLT_MAX);
        io.AddMouseButtonEvent(0, pointer.IsAvailable && pointer.IsDown);
        io.AddMouseWheelEvent(0.0F, pointer.IsAvailable ? pointer.Wheel : 0.0F);
        io.AddKeyEvent(ImGuiKey_Backspace, pointer.IsErasing);
        AddKeys(io, pointer);
        if (!pointer.Pasted.empty())
        {
            Pasted = pointer.Pasted;
        }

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

    std::string Host::TakeCopied()
    {
        return std::exchange(Copied, {});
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
