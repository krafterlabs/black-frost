#include "theme.h"

#include <imgui.h>

namespace bfrost::imgui
{
    namespace
    {
        struct Palette
        {
        public:
            u32 Gap;
            u32 Panel;
            u32 Field;
            u32 Edge;
            u32 Line;
            u32 Raise;
            u32 Pick;
            u32 On;
            u32 Text;
            u32 Dim;
        };

        constexpr Palette GRAPHITE{.Gap = 0x161618,
                                   .Panel = 0x242427,
                                   .Field = 0x1A1A1D,
                                   .Edge = 0x3B3B40,
                                   .Line = 0x333337,
                                   .Raise = 0x343438,
                                   .Pick = 0x424248,
                                   .On = 0xECECEE,
                                   .Text = 0xECECEE,
                                   .Dim = 0x9F9FA6};
        constexpr Palette PAPER{.Gap = 0xC8C8C8,
                                .Panel = 0xF5F5F5,
                                .Field = 0xFFFFFF,
                                .Edge = 0xC4C4C4,
                                .Line = 0xD6D6D6,
                                .Raise = 0xE2E2E2,
                                .Pick = 0xDCDCDC,
                                .On = 0x262626,
                                .Text = 0x1A1A1A,
                                .Dim = 0x555555};
        constexpr Palette NIGHT{.Gap = 0x0B0B0B,
                                .Panel = 0x151515,
                                .Field = 0x0A0A0A,
                                .Edge = 0x333333,
                                .Line = 0x262626,
                                .Raise = 0x222222,
                                .Pick = 0x2E2E2E,
                                .On = 0xE9A954,
                                .Text = 0xC9C9C9,
                                .Dim = 0x7C7C7C};
        constexpr f32 FONT_SIZE = 13.0F;

        ImVec4 Solid(u32 hex)
        {
            const auto part = [hex](u32 shift)
            {
                return static_cast<f32>((hex >> shift) & 0xFFU) / 255.0F;
            };

            return {part(16), part(8), part(0), 1.0F};
        }

        void Paint(ImGuiStyle& style, const Palette& palette)
        {
            style.Colors[ImGuiCol_WindowBg] = Solid(palette.Panel);
            style.Colors[ImGuiCol_ChildBg] = Solid(palette.Panel);
            style.Colors[ImGuiCol_PopupBg] = Solid(palette.Panel);
            style.Colors[ImGuiCol_MenuBarBg] = Solid(palette.Gap);
            style.Colors[ImGuiCol_DockingEmptyBg] = Solid(palette.Gap);
            style.Colors[ImGuiCol_Border] = Solid(palette.Line);
            style.Colors[ImGuiCol_Separator] = Solid(palette.Line);
            style.Colors[ImGuiCol_SeparatorHovered] = Solid(palette.Dim);
            style.Colors[ImGuiCol_SeparatorActive] = Solid(palette.On);
            style.Colors[ImGuiCol_Text] = Solid(palette.Text);
            style.Colors[ImGuiCol_TextDisabled] = Solid(palette.Dim);
            style.Colors[ImGuiCol_FrameBg] = Solid(palette.Field);
            style.Colors[ImGuiCol_FrameBgHovered] = Solid(palette.Raise);
            style.Colors[ImGuiCol_FrameBgActive] = Solid(palette.Pick);
            style.Colors[ImGuiCol_TitleBg] = Solid(palette.Panel);
            style.Colors[ImGuiCol_TitleBgActive] = Solid(palette.Panel);
            style.Colors[ImGuiCol_TitleBgCollapsed] = Solid(palette.Panel);
            style.Colors[ImGuiCol_Button] = Solid(palette.Raise);
            style.Colors[ImGuiCol_ButtonHovered] = Solid(palette.Pick);
            style.Colors[ImGuiCol_ButtonActive] = Solid(palette.Pick);
            style.Colors[ImGuiCol_Header] = Solid(palette.Pick);
            style.Colors[ImGuiCol_HeaderHovered] = Solid(palette.Raise);
            style.Colors[ImGuiCol_HeaderActive] = Solid(palette.Pick);
            style.Colors[ImGuiCol_Tab] = Solid(palette.Panel);
            style.Colors[ImGuiCol_TabHovered] = Solid(palette.Raise);
            style.Colors[ImGuiCol_TabSelected] = Solid(palette.Pick);
            style.Colors[ImGuiCol_TabDimmed] = Solid(palette.Panel);
            style.Colors[ImGuiCol_TabDimmedSelected] = Solid(palette.Raise);
            style.Colors[ImGuiCol_DockingPreview] = Solid(palette.Pick);
            style.Colors[ImGuiCol_CheckMark] = Solid(palette.On);
            style.Colors[ImGuiCol_SliderGrab] = Solid(palette.Dim);
            style.Colors[ImGuiCol_SliderGrabActive] = Solid(palette.On);
            style.Colors[ImGuiCol_ScrollbarBg] = Solid(palette.Panel);
            style.Colors[ImGuiCol_ScrollbarGrab] = Solid(palette.Edge);
            style.Colors[ImGuiCol_ScrollbarGrabHovered] = Solid(palette.Dim);
            style.Colors[ImGuiCol_ScrollbarGrabActive] = Solid(palette.On);
            style.Colors[ImGuiCol_ResizeGrip] = Solid(palette.Edge);
            style.Colors[ImGuiCol_ResizeGripHovered] = Solid(palette.Dim);
            style.Colors[ImGuiCol_ResizeGripActive] = Solid(palette.On);
            style.Colors[ImGuiCol_PlotLines] = Solid(palette.On);
            style.Colors[ImGuiCol_PlotLinesHovered] = Solid(palette.On);
            style.Colors[ImGuiCol_PlotHistogram] = Solid(palette.On);
            style.Colors[ImGuiCol_PlotHistogramHovered] = Solid(palette.On);
        }

        void Shape(ImGuiStyle& style)
        {
            style.WindowRounding = 12.0F;
            style.ChildRounding = 9.0F;
            style.FrameRounding = 7.0F;
            style.PopupRounding = 7.0F;
            style.TabRounding = 7.0F;
            style.GrabRounding = 7.0F;
            style.WindowPadding = {10.0F, 10.0F};
            style.ItemSpacing = {6.0F, 4.0F};
            style.WindowBorderSize = 1.0F;
        }
    }  // namespace

    void ApplyTheme(ImGuiStyle& style, const application::DebugStyle& look)
    {
        Shape(style);
        Paint(style, look.Theme == application::DebugTheme::Light ? PAPER : GRAPHITE);
        style.ScaleAllSizes(look.Scale);
        style.FontSizeBase = FONT_SIZE;
        style.FontScaleMain = look.Scale;
    }

    void ApplyEditorTheme(ImGuiStyle& style, const application::DebugStyle& look, f32 fontSize)
    {
        const Palette& palette = look.Theme == application::DebugTheme::Light ? PAPER : NIGHT;
        Shape(style);
        Paint(style, palette);
        style.Colors[ImGuiCol_Header] = Solid(ACCENT);
        style.Colors[ImGuiCol_HeaderActive] = Solid(ACCENT);
        style.Colors[ImGuiCol_TitleBg] = Solid(palette.Gap);
        style.Colors[ImGuiCol_TitleBgActive] = Solid(palette.Gap);
        style.Colors[ImGuiCol_Tab] = Solid(palette.Gap);
        style.Colors[ImGuiCol_TabDimmed] = Solid(palette.Gap);
        style.Colors[ImGuiCol_TabSelected] = Solid(palette.Raise);
        style.Colors[ImGuiCol_TabDimmedSelected] = Solid(palette.Raise);
        style.Colors[ImGuiCol_TabSelectedOverline] = Solid(ACCENT);
        style.Colors[ImGuiCol_TabDimmedSelectedOverline] = Solid(palette.Raise);
        style.Colors[ImGuiCol_CheckMark] = Solid(ACCENT);
        style.WindowRounding = 0.0F;
        style.ChildRounding = 0.0F;
        style.FrameRounding = 3.0F;
        style.PopupRounding = 3.0F;
        style.TabRounding = 3.0F;
        style.GrabRounding = 3.0F;
        style.WindowPadding = {6.0F, 6.0F};
        style.FramePadding = {6.0F, 3.0F};
        style.ItemSpacing = {6.0F, 3.0F};
        style.IndentSpacing = 14.0F;
        style.DockingSeparatorSize = 3.0F;
        style.WindowMenuButtonPosition = ImGuiDir_None;
        style.ScrollbarSize = 10.0F;
        style.ScaleAllSizes(look.Scale);
        style.FontSizeBase = fontSize;
        style.FontScaleMain = look.Scale;
    }

}  // namespace bfrost::imgui
