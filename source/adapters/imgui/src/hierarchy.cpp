#include "hierarchy.h"

#include "theme.h"

#include <imgui.h>

namespace bfrost::imgui
{
    namespace
    {
        constexpr f32 REFRESH_SECONDS = 0.5F;
    }  // namespace

    void Hierarchy::Show(world::World& world, f32 seconds)
    {
        ImGui::SetNextItemWidth(-1.0F);
        ImGui::InputTextWithHint("##search", "Search...", Search.data(), Search.size());
        Refresh(world, seconds);
        if (ImGui::BeginChild("rows"))
        {
            ShowRows();
        }

        ImGui::EndChild();
    }

    world::EntityId Hierarchy::Selected() const
    {
        return Picked;
    }

    void Hierarchy::Refresh(world::World& world, f32 seconds)
    {
        Age += seconds;
        const std::string_view search{Search.data()};
        if (!IsStale && world.Size() == Entities && search == Searched && Age < REFRESH_SECONDS)
        {
            return;
        }

        Rows = application::OutlineOf(world, search);
        Searched = search;
        Entities = world.Size();
        Age = 0.0F;
        IsStale = false;
    }

    void Hierarchy::ShowRows()
    {
        for (const application::OutlineRow& row : Rows)
        {
            if (row.Group.empty())
            {
                ShowEntry(row.Entries.front());
                continue;
            }

            if (!Searched.empty())
            {
                ImGui::SetNextItemOpen(true);
            }

            ImGui::PushStyleColor(ImGuiCol_Header, ImGui::GetStyleColorVec4(ImGuiCol_HeaderHovered));
            const bool isOpen = ImGui::TreeNodeEx(row.Group.c_str(), ImGuiTreeNodeFlags_SpanAvailWidth, "%s (%zu)",
                                                  row.Group.c_str(), row.Entries.size());
            ImGui::PopStyleColor();
            if (!isOpen)
            {
                continue;
            }

            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(row.Entries.size()));
            while (clipper.Step())
            {
                for (int at = clipper.DisplayStart; at < clipper.DisplayEnd; ++at)
                {
                    ShowEntry(row.Entries[static_cast<usize>(at)]);
                }
            }

            ImGui::TreePop();
        }
    }

    void Hierarchy::ShowEntry(const application::OutlineEntry& entry)
    {
        const bool isPicked = entry.Entity == Picked;
        ImGui::PushID(static_cast<int>(entry.Entity.Index));
        if (isPicked)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32_BLACK);
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImGui::GetStyleColorVec4(ImGuiCol_Header));
        }

        if (ImGui::Selectable(entry.Name.c_str(), isPicked))
        {
            Picked = entry.Entity;
        }

        if (isPicked)
        {
            ImGui::PopStyleColor(2);
        }

        ImGui::PopID();
    }

}  // namespace bfrost::imgui
