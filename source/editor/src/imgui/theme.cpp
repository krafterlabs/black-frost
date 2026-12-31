#include "theme.h"

#include <imgui.h>

namespace bfrost::editor
{
    namespace
    {
        constexpr Palette NIGHT{.Gap = 0x0B0D10,
                                .Bar = 0x121418,
                                .BarTop = 0x22262D,
                                .TabStrip = 0x111317,
                                .Field = 0x0F1114,
                                .Panel = 0x171A1F,
                                .Header = 0x20252C,
                                .Hover = 0x272C34,
                                .Line = 0x282D35,
                                .Edge = 0x2E343D,
                                .Text = 0xE6E9EE,
                                .Soft = 0xAEB6C2,
                                .Dim = 0x8B94A1,
                                .Off = 0x626B77,
                                .Accent = 0xF2A63B,
                                .OnAccent = 0x17130B,
                                .Play = 0x2F7D46,
                                .Water = 0x6AA9F0,
                                .Model = 0xB98CF0,
                                .Gate = 0x46C4B2,
                                .Folder = 0xE3B25F,
                                .Info = 0x8FB8E8,
                                .Warning = 0xF0C654,
                                .Error = 0xFF7B72,
                                .Running = 0x8CC265};
        constexpr Palette PAPER{.Gap = 0xC8CCD2,
                                .Bar = 0xE4E7EB,
                                .BarTop = 0xEEF0F3,
                                .TabStrip = 0xE4E7EB,
                                .Field = 0xFFFFFF,
                                .Panel = 0xF5F5F5,
                                .Header = 0xE4E7EB,
                                .Hover = 0xD8DCE2,
                                .Line = 0xD0D4DA,
                                .Edge = 0xC2C7CF,
                                .Text = 0x1A1D21,
                                .Soft = 0x3D4450,
                                .Dim = 0x565E6A,
                                .Off = 0x969DA8,
                                .Accent = 0xF2A63B,
                                .OnAccent = 0x17130B,
                                .Play = 0x2F7D46,
                                .Water = 0x2F66AD,
                                .Model = 0x7A4FC0,
                                .Gate = 0x1F7F72,
                                .Folder = 0xA9761F,
                                .Info = 0x2F66AD,
                                .Warning = 0x8A6400,
                                .Error = 0xB5403C,
                                .Running = 0x48792A};

        ImVec4 Solid(u32 hex, f32 alpha = 1.0F)
        {
            const auto part = [hex](u32 shift)
            {
                return static_cast<f32>((hex >> shift) & 0xFFU) / 255.0F;
            };

            return {part(16), part(8), part(0), alpha};
        }

        void PaintPanels(ImGuiStyle& style, const Palette& palette)
        {
            style.Colors[ImGuiCol_WindowBg] = Solid(palette.Panel);
            style.Colors[ImGuiCol_ChildBg] = Solid(palette.Panel, 0.0F);
            style.Colors[ImGuiCol_PopupBg] = Solid(palette.Bar);
            style.Colors[ImGuiCol_MenuBarBg] = Solid(palette.Bar);
            style.Colors[ImGuiCol_DockingEmptyBg] = Solid(palette.Gap);
            style.Colors[ImGuiCol_Border] = Solid(palette.Edge);
            style.Colors[ImGuiCol_Separator] = Solid(palette.Gap);
            style.Colors[ImGuiCol_SeparatorHovered] = Solid(palette.Dim);
            style.Colors[ImGuiCol_SeparatorActive] = Solid(palette.Accent);
            style.Colors[ImGuiCol_Text] = Solid(palette.Text);
            style.Colors[ImGuiCol_TextDisabled] = Solid(palette.Dim);
            style.Colors[ImGuiCol_DockingPreview] = Solid(palette.Accent, 0.4F);
        }

        void PaintControls(ImGuiStyle& style, const Palette& palette)
        {
            style.Colors[ImGuiCol_FrameBg] = Solid(palette.Field);
            style.Colors[ImGuiCol_FrameBgHovered] = Solid(palette.Field);
            style.Colors[ImGuiCol_FrameBgActive] = Solid(palette.Field);
            style.Colors[ImGuiCol_Button] = Solid(palette.Hover);
            style.Colors[ImGuiCol_ButtonHovered] = Solid(palette.Hover);
            style.Colors[ImGuiCol_ButtonActive] = Solid(palette.Edge);
            style.Colors[ImGuiCol_Header] = Solid(palette.Hover);
            style.Colors[ImGuiCol_HeaderHovered] = Solid(palette.Hover);
            style.Colors[ImGuiCol_HeaderActive] = Solid(palette.Edge);
            style.Colors[ImGuiCol_CheckMark] = Solid(palette.Accent);
            style.Colors[ImGuiCol_ScrollbarBg] = Solid(palette.Panel, 0.0F);
            style.Colors[ImGuiCol_ScrollbarGrab] = Solid(palette.Edge);
            style.Colors[ImGuiCol_ScrollbarGrabHovered] = Solid(palette.Off);
            style.Colors[ImGuiCol_ScrollbarGrabActive] = Solid(palette.Accent);
            style.Colors[ImGuiCol_PlotLines] = Solid(palette.Accent);
            style.Colors[ImGuiCol_PlotLinesHovered] = Solid(palette.Accent);
        }

        void PaintTabs(ImGuiStyle& style, const Palette& palette)
        {
            for (const ImGuiCol strip : {ImGuiCol_TitleBg, ImGuiCol_TitleBgActive, ImGuiCol_TitleBgCollapsed,
                                         ImGuiCol_Tab, ImGuiCol_TabDimmed})
            {
                style.Colors[strip] = Solid(palette.TabStrip);
            }

            style.Colors[ImGuiCol_TabHovered] = Solid(palette.Hover);
            style.Colors[ImGuiCol_TabSelected] = Solid(palette.Panel);
            style.Colors[ImGuiCol_TabDimmedSelected] = Solid(palette.Panel);
            style.Colors[ImGuiCol_TabSelectedOverline] = Solid(palette.Accent);
            style.Colors[ImGuiCol_TabDimmedSelectedOverline] = Solid(palette.Accent);
        }

        void Shape(ImGuiStyle& style)
        {
            style.WindowRounding = 0.0F;
            style.ChildRounding = 0.0F;
            style.FrameRounding = 4.0F;
            style.PopupRounding = 7.0F;
            style.TabRounding = 0.0F;
            style.GrabRounding = 4.0F;
            style.ScrollbarRounding = 2.0F;
            style.ScrollbarSize = 6.0F;
            style.WindowPadding = {8.0F, 8.0F};
            style.FramePadding = {8.0F, 4.0F};
            style.ItemSpacing = {8.0F, 4.0F};
            style.ItemInnerSpacing = {6.0F, 4.0F};
            style.WindowBorderSize = 0.0F;
            style.PopupBorderSize = 1.0F;
            style.DockingSeparatorSize = 4.0F;
            style.TabBarBorderSize = 1.0F;
            style.TabBarOverlineSize = 2.0F;
            style.WindowMenuButtonPosition = ImGuiDir_None;
        }
    }  // namespace

    Look ApplyTheme(ImGuiStyle& style, const EditorSettings& settings)
    {
        const Palette& palette = settings.Colours == Theme::Light ? PAPER : NIGHT;
        Shape(style);
        PaintPanels(style, palette);
        PaintControls(style, palette);
        PaintTabs(style, palette);
        style.DockingSeparatorSize = settings.Layout.PanelGap;
        style.ScaleAllSizes(settings.UiScale);
        style.FontSizeBase = settings.FontSize;
        style.FontScaleMain = settings.UiScale;
        return {.Colours = palette,
                .Scale = settings.UiScale,
                .Text = settings.FontSize,
                .Small = settings.FontSize - 1.0F,
                .Tag = settings.FontSize - 2.0F,
                .Sizes = settings.Layout};
    }

}  // namespace bfrost::editor
