#pragma once

#include "imgui/widgets.h"
#include "settings.h"

#include <array>

namespace bfrost::editor
{

    inline constexpr std::array<const char*, PANEL_COUNT> TITLES{"\uf1b2  Hierarchy###hierarchy",
                                                                 "\uf1de  Properties###properties",
                                                                 "\uf0ac  Scene###scene",
                                                                 "\uf04b  Game###game",
                                                                 "\uf07b  Content browser###content",
                                                                 "\uf05a  Console###console",
                                                                 "\uf201  Statistics###statistics"};

    constexpr const char* TitleOf(PanelId panel)
    {
        return TITLES[static_cast<usize>(panel)];
    }

    class Dock
    {
    public:
        void Show(const Look& look);
        void Rebuild();
        ImGuiID Centre() const;
        bool IsSettled(const Look& look) const;
        LayoutSettings Measured(const LayoutSettings& usual) const;
        void Save(const EditorSettings& settings, const std::array<bool, PANEL_COUNT>& shown) const;

        template <typename Content>
        static void Panel(const Look& look, const char* title, bool& isShown, Content&& content, bool isBuilt = true)
        {
            if (!isShown)
            {
                return;
            }

            if (Begin(look, title, isShown, isBuilt))
            {
                content();
                Decorate(look);
            }

            End();
        }

    private:
        static bool Begin(const Look& look, const char* title, bool& isShown, bool isBuilt);
        static void Decorate(const Look& look);
        static void End();
        void Build(ImGuiID id, const Look& look);
        void Shadows(const Look& look) const;
        void TabExtras(const Look& look) const;

    private:
        std::array<ImGuiID, AREA_COUNT> Nodes{};
        usize Fronted = 0;
        bool IsBuilt = false;
    };

}  // namespace bfrost::editor
