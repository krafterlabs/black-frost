#include "dock.h"

#include "imgui/icons.h"

#include <imgui_internal.h>

namespace bfrost::editor
{
    namespace
    {
        ImVec2 TabPadding(const Look& look)
        {
            return {12.0F * look.Scale, (look.Sizes.TabHeight * look.Scale - ImGui::GetFontSize()) * 0.5F};
        }

        void TabButton(const Look& look, ImGuiID id, const char* glyph)
        {
            const ImGuiDockNode* node = ImGui::DockBuilderGetNode(id);
            if (node == nullptr || node->HostWindow == nullptr || !node->IsVisible)
            {
                return;
            }

            const ImVec2 from{node->Pos.x + node->Size.x - 26.0F * look.Scale, node->Pos.y + 5.0F * look.Scale};
            const ImVec2 to{from.x + 20.0F * look.Scale, from.y + 20.0F * look.Scale};
            Write(look, *node->HostWindow->DrawList, {from.x + 3.0F * look.Scale, from.y + 3.0F * look.Scale},
                  look.Colours.Off, glyph);
            if (ImGui::IsMouseHoveringRect(from, to, false))
            {
                ImGui::SetTooltip("not built yet");
            }
        }
    }  // namespace

    void Dock::Rebuild()
    {
        IsBuilt = false;
    }

    void Dock::Show(const Look& look)
    {
        const ImGuiViewport& viewport = *ImGui::GetMainViewport();
        const f32 gap = look.Sizes.PanelGap * look.Scale;
        ImGui::SetNextWindowPos(viewport.WorkPos);
        ImGui::SetNextWindowSize(viewport.WorkSize);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {gap, gap});
        ImGui::PushStyleColor(ImGuiCol_WindowBg, Paint(look.Colours.Gap));
        // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
        constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking |
                                           ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                                           ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
        ImGui::Begin("##host", nullptr, flags);
        ImGui::PopStyleColor();
        const ImGuiID id = ImGui::GetID("dock");
        if (!IsBuilt)
        {
            Build(id, look);
        }

        Shadows(look);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, TabPadding(look));
        ImGui::PushStyleColor(ImGuiCol_Border, Paint(look.Colours.Gap));
        ImGui::DockSpace(
            id, {0.0F, 0.0F},
            static_cast<ImGuiDockNodeFlags>(ImGuiDockNodeFlags_NoCloseButton | ImGuiDockNodeFlags_NoWindowMenuButton));
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
        TabExtras(look);
        if (Fronted <= look.Sizes.Front.size())
        {
            if (Fronted > 0)
            {
                ImGui::SetWindowFocus(TitleOf(look.Sizes.Front[Fronted - 1]));
            }

            ++Fronted;
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void Dock::Build(ImGuiID id, const Look& look)
    {
        const LayoutSettings& sizes = look.Sizes;
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        const f32 bars = sizes.MenuHeight + (sizes.HasToolbar ? sizes.ToolbarHeight : 0.0F) +
                         (sizes.HasStatusBar ? sizes.StatusHeight : 0.0F) + sizes.PanelGap * 2.0F;
        ImGui::DockBuilderRemoveNode(id);
        ImGui::DockBuilderAddNode(id, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(id,
                                      {screen.x - sizes.PanelGap * 2.0F * look.Scale, screen.y - bars * look.Scale});
        const auto has = [&sizes](Area area)
        {
            return !sizes.Areas[static_cast<usize>(area)].empty();
        };

        const auto split = [](ImGuiID& from, ImGuiDir side, f32 share)
        {
            return ImGui::DockBuilderSplitNode(from, side, share, nullptr, &from);
        };

        ImGuiID middle = id;
        ImGuiID left = 0;
        ImGuiID under = 0;
        ImGuiID bottom = 0;
        ImGuiID corner = 0;
        if (has(Area::LeftTop) || has(Area::LeftBottom))
        {
            left = split(middle, ImGuiDir_Left, sizes.LeftWidth);
            under = has(Area::LeftTop) && has(Area::LeftBottom)
                        ? split(left, ImGuiDir_Down, 1.0F - sizes.HierarchyHeight)
                        : left;
        }

        if (has(Area::BottomLeft) || has(Area::BottomRight))
        {
            bottom = split(middle, ImGuiDir_Down, sizes.BottomHeight);
            corner = has(Area::BottomLeft) && has(Area::BottomRight) ? split(bottom, ImGuiDir_Right, sizes.ConsoleWidth)
                                                                     : bottom;
        }

        Nodes = {left, under, middle, bottom, corner};
        for (usize area = 0; area < AREA_COUNT; ++area)
        {
            for (const PanelId panel : sizes.Areas[area])
            {
                ImGui::DockBuilderDockWindow(TitleOf(panel), Nodes[area]);
            }
        }

        ImGui::DockBuilderFinish(id);
        Fronted = 0;
        IsBuilt = true;
    }

    void Dock::Shadows(const Look& look) const
    {
        for (const ImGuiID id : Nodes)
        {
            const ImGuiDockNode* node = ImGui::DockBuilderGetNode(id);
            if (node != nullptr && node->IsVisible && node->Size.x > 0.0F)
            {
                const Box box{node->Pos, {node->Pos.x + node->Size.x, node->Pos.y + node->Size.y}};
                Shadow(look, *ImGui::GetWindowDrawList(), box, look.Sizes.PanelRounding * look.Scale);
            }
        }
    }

    void Dock::TabExtras(const Look& look) const
    {
        for (usize area = 0; area < AREA_COUNT; ++area)
        {
            for (const PanelId panel : look.Sizes.Areas[area])
            {
                if (panel == PanelId::Hierarchy || panel == PanelId::Scene)
                {
                    TabButton(look, Nodes[area], panel == PanelId::Hierarchy ? icon::PLUS : icon::MORE);
                }
            }
        }
    }

    bool Dock::Begin(const Look& look, const char* title, bool& isShown, bool isBuilt)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, TabPadding(look));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0F, 0.0F});
        // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
        constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        ImGui::PushStyleColor(ImGuiCol_Text, isBuilt ? ImGui::GetColorU32(ImGuiCol_Text) : Paint(look.Colours.Off));
        const bool isOpen = ImGui::Begin(title, &isShown, flags);
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(2);
        if (!isBuilt)
        {
            NotBuiltTip();
        }

        return isOpen;
    }

    void Dock::Decorate(const Look& look)
    {
        const ImGuiWindow& window = *ImGui::GetCurrentWindow();
        const ImVec2 from = window.Pos;
        const Box box{from, {from.x + window.Size.x, from.y + window.Size.y}};
        ImGui::PushClipRect(box.From, box.To, false);
        ImGui::SetCursorScreenPos(from);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0F, 0.0F});
        // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
        constexpr ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar;
        if (ImGui::BeginChild("##edge", window.Size, ImGuiChildFlags_None, flags))
        {
            ImDrawList& list = *ImGui::GetWindowDrawList();
            const f32 under = from.y + look.Sizes.TabHeight * look.Scale;
            const ImU32 dark = IM_COL32(0, 0, 0, look.Sizes.HasShadows ? 60 : 0);
            list.AddRectFilledMultiColor({from.x, under}, {box.To.x, under + 4.0F * look.Scale}, dark, dark, 0, 0);
            const f32 rounding = look.Sizes.PanelRounding * look.Scale;
            if (rounding > 0.0F)
            {
                RoundCorners(list, box, rounding, look.Colours.Gap);
            }

            Edge(list, box, look.Colours.Line, rounding);
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::PopClipRect();
    }

    void Dock::End()
    {
        ImGui::End();
    }

}  // namespace bfrost::editor
