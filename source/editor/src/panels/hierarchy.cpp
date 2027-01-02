#include "hierarchy.h"

#include "entityKind.h"
#include "imgui/icons.h"

#include <algorithm>
#include <cstring>
#include <format>
#include <utility>

namespace bfrost::editor
{
    namespace
    {
        constexpr f32 REFRESH_SECONDS = 0.5F;
        constexpr f32 EYE_WIDTH = 38.0F;
        constexpr const char* PAYLOAD = "entity";

        void Column(const Look& look, ImDrawList& list, const Box& row, const char* glyph, u32 colour)
        {
            const f32 left = row.To.x - EYE_WIDTH * look.Scale;
            list.AddLine({left, row.From.y}, {left, row.To.y}, Paint(look.Colours.Edge), look.Scale);
            Write(look, list,
                  {left + (EYE_WIDTH * look.Scale - TextWidth(look, glyph, look.Small)) * 0.5F,
                   Centred(look, row.From.y, look.Sizes.RowHeight, look.Small)},
                  colour, glyph, look.Small);
        }

        void Count(const Look& look, ImVec2 at, usize entries)
        {
            ImDrawList& list = *ImGui::GetWindowDrawList();
            std::array<char, 16> count{};
            std::format_to_n(count.data(), count.size() - 1, "{}", entries);
            const f32 room = TextWidth(look, count.data(), look.Tag) + 12.0F * look.Scale;
            const f32 pill = Centred(look, at.y, look.Sizes.RowHeight, 14.0F);
            Fill(list, {{at.x, pill}, {at.x + room, pill + 14.0F * look.Scale}}, look.Colours.Hover, 7.0F * look.Scale);
            Write(look, list, {at.x + 6.0F * look.Scale, Centred(look, at.y, look.Sizes.RowHeight, look.Tag)},
                  look.Colours.Soft, count.data(), look.Tag);
        }

        struct RowState
        {
        public:
            bool IsPicked = false;
            bool IsHovered = false;
            bool IsStriped = false;
        };

        void Back(const Look& look, ImDrawList& list, const Box& row, const RowState& state)
        {
            if (state.IsPicked)
            {
                Fill(list, row, look.Colours.Accent);
            }
            else if (state.IsHovered)
            {
                Fill(list, row, look.Colours.Hover);
            }
            else if (state.IsStriped)
            {
                list.AddRectFilled(row.From, row.To, Paint(look.Colours.Text, 0.02F));
            }
        }

        void ShowHead(const Look& look)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const f32 width = ImGui::GetContentRegionAvail().x;
            const Box row{from, {from.x + width, from.y + look.Sizes.RowHeight * look.Scale}};
            ImDrawList& list = *ImGui::GetWindowDrawList();
            Fill(list, row, look.Colours.Header);
            Write(look, list,
                  {from.x + look.Sizes.Padding * look.Scale, Centred(look, from.y, look.Sizes.RowHeight, look.Tag)},
                  look.Colours.Soft, "Name", look.Tag);
            Column(look, list, row, icon::EYE, look.Colours.Soft);
            ImGui::Dummy({width, look.Sizes.RowHeight * look.Scale});
        }

        void ShowSearch(const Look& look, u32 entities, std::span<char> search, bool isFocusWanted)
        {
            std::array<char, 48> hint{};
            std::format_to_n(hint.data(), hint.size() - 1, "Search {} entities", entities);
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const f32 side = std::max(look.Sizes.Padding - 2.0F, 0.0F) * look.Scale;
            const ImVec2 at{from.x + side, from.y + 5.0F * look.Scale};
            const f32 width = ImGui::GetContentRegionAvail().x - side * 2.0F;
            ImGui::SetCursorScreenPos(at);
            if (isFocusWanted)
            {
                ImGui::SetKeyboardFocusHere();
            }

            SearchField(look, hint.data(), search, width, 26.0F * look.Scale);
            ImGui::SetCursorScreenPos({from.x, from.y + 36.0F * look.Scale});
        }
    }  // namespace

    void Hierarchy::Show(const Look& look, world::World& world, f32 seconds, application::Commands& commands)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0.0F, 0.0F});
        ShowSearch(look, world.Size(), Search, std::exchange(IsFindWanted, false));
        Refresh(world, seconds);
        ShowHead(look);
        if (ImGui::BeginChild("rows"))
        {
            ShowRows(look, world, commands);
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();
    }

    world::EntityId Hierarchy::Selected() const
    {
        return Picked;
    }

    void Hierarchy::Select(world::EntityId entity)
    {
        Picked = entity;
        IsStale = true;
        IsRevealWanted = true;
    }

    void Hierarchy::SelectStep(world::World& world, i32 step)
    {
        std::vector<OutlineEntry> all;
        for (const OutlineRow& row : OutlineOf(world, Search.data()))
        {
            all.insert(all.end(), row.Entries.begin(), row.Entries.end());
        }

        if (all.empty())
        {
            return;
        }

        const auto count = static_cast<i32>(all.size());
        const auto at = std::ranges::find(all, Picked, &OutlineEntry::Entity);
        const i32 from = at == all.end() ? (step > 0 ? -1 : 0) : static_cast<i32>(at - all.begin());
        Picked = all[static_cast<usize>((from + step + count) % count)].Entity;
        IsRevealWanted = true;
    }

    void Hierarchy::Find()
    {
        IsFindWanted = true;
    }

    std::optional<Adoption> Hierarchy::TakeDrop()
    {
        return std::exchange(Dropped, std::nullopt);
    }

    void Hierarchy::Drag(const OutlineEntry& entry)
    {
        if (ImGui::BeginDragDropSource())
        {
            ImGui::SetDragDropPayload(PAYLOAD, &entry.Entity, sizeof(entry.Entity));
            ImGui::TextUnformatted(entry.Name.c_str());
            ImGui::EndDragDropSource();
        }

        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(PAYLOAD))
            {
                world::EntityId child;
                std::memcpy(&child, payload->Data, sizeof(child));
                Dropped = Adoption{.Child = child, .Parent = entry.Entity};
            }

            ImGui::EndDragDropTarget();
        }
    }

    void Hierarchy::Refresh(world::World& world, f32 seconds)
    {
        Age += seconds;
        const std::string_view search{Search.data()};
        if (!IsStale && world.Size() == Entities && search == Searched && Age < REFRESH_SECONDS)
        {
            return;
        }

        Rows = OutlineOf(world, search);
        Searched = search;
        Entities = world.Size();
        Age = 0.0F;
        IsStale = false;
    }

    void Hierarchy::Flatten()
    {
        Lines.clear();
        for (const OutlineRow& row : Rows)
        {
            if (row.Group.empty())
            {
                for (const OutlineEntry& entry : row.Entries)
                {
                    Lines.push_back({.Group = nullptr, .Entry = &entry});
                }

                continue;
            }

            Lines.push_back({.Group = &row});
            if (Searched.empty() && !Open.contains(row.Group))
            {
                continue;
            }

            for (const OutlineEntry& entry : row.Entries)
            {
                Lines.push_back({.Group = nullptr, .Entry = &entry, .IsInside = true});
            }
        }
    }

    void Hierarchy::Reveal(const Look& look)
    {
        for (const OutlineRow& row : Rows)
        {
            if (!row.Group.empty() &&
                std::ranges::find(row.Entries, Picked, &OutlineEntry::Entity) != row.Entries.end())
            {
                Open.insert(row.Group);
            }
        }

        Flatten();
        const auto at = std::ranges::find_if(Lines, [this](const Line& line)
                                             { return line.Group == nullptr && line.Entry->Entity == Picked; });
        if (at != Lines.end())
        {
            const f32 row = look.Sizes.RowHeight * look.Scale;
            const f32 top = static_cast<f32>(at - Lines.begin()) * row;
            const f32 shown = ImGui::GetWindowHeight();
            if (top < ImGui::GetScrollY() || top + row > ImGui::GetScrollY() + shown)
            {
                ImGui::SetScrollY(std::max(top - shown * 0.5F, 0.0F));
            }
        }
    }

    void Hierarchy::ShowRows(const Look& look, world::World& world, application::Commands& commands)
    {
        Flatten();
        if (std::exchange(IsRevealWanted, false))
        {
            Reveal(look);
        }

        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(Lines.size()), look.Sizes.RowHeight * look.Scale);
        while (clipper.Step())
        {
            for (int at = clipper.DisplayStart; at < clipper.DisplayEnd; ++at)
            {
                ShowRow(look, world, Lines[static_cast<usize>(at)], at, commands);
            }
        }
    }

    void Hierarchy::ShowRow(const Look& look, world::World& world, const Line& line, int number,
                            application::Commands& commands)
    {
        const OutlineEntry& entry = line.Group != nullptr ? line.Group->Entries.front() : *line.Entry;
        const bool isPicked = line.Group == nullptr && entry.Entity == Picked;
        const ImVec2 from = ImGui::GetCursorScreenPos();
        const f32 width = ImGui::GetContentRegionAvail().x;
        const Box row{from, {from.x + width, from.y + look.Sizes.RowHeight * look.Scale}};
        ImGui::PushID(number);
        const bool isPressed =
            ImGui::InvisibleButton("row", {width - EYE_WIDTH * look.Scale, look.Sizes.RowHeight * look.Scale});
        const bool isHovered = ImGui::IsItemHovered();
        if (line.Group == nullptr)
        {
            Drag(entry);
        }

        ImGui::SameLine();
        const bool isEyePressed =
            ImGui::InvisibleButton("eye", {EYE_WIDTH * look.Scale, look.Sizes.RowHeight * look.Scale});
        const world::Shape* shape = world.Find<world::Shape>(entry.Entity);
        const bool hasEye = line.Group == nullptr && shape != nullptr;
        if (hasEye)
        {
            Tooltip("Show or hide; not saved");
        }

        ImGui::PopID();

        ImDrawList& list = *ImGui::GetWindowDrawList();
        Back(look, list, row, {.IsPicked = isPicked, .IsHovered = isHovered, .IsStriped = number % 2 == 0});

        if (isEyePressed && hasEye)
        {
            world::Shape edited = *shape;
            edited.IsHidden = !edited.IsHidden;
            commands.Post({entry.Entity, edited});
        }

        const bool isHidden = hasEye && shape->IsHidden;
        const EntityKind kind = KindOf(look, world, entry.Entity);
        const u32 text = isPicked ? look.Colours.OnAccent : isHidden ? look.Colours.Dim : look.Colours.Text;
        const f32 top = Centred(look, from.y, look.Sizes.RowHeight, look.Text);
        const u32 depth = (line.IsInside ? 1U : 0U) + (line.Group != nullptr ? 0U : entry.Depth);
        f32 left = from.x + (look.Sizes.Padding + 16.0F * static_cast<f32>(depth)) * look.Scale;
        if (line.Group != nullptr)
        {
            const bool isOpen = !Searched.empty() || Open.contains(line.Group->Group);
            Write(look, list, {left, top + look.Scale}, look.Colours.Soft, isOpen ? icon::DOWN : icon::RIGHT, look.Tag);
        }

        left += 18.0F * look.Scale;
        Write(look, list, {left, top}, isPicked ? look.Colours.OnAccent : kind.Colour, kind.Icon);
        left += 20.0F * look.Scale;
        const char* name = line.Group != nullptr ? line.Group->Group.c_str() : entry.Name.c_str();
        list.PushClipRect(row.From, {row.To.x - EYE_WIDTH * look.Scale, row.To.y}, true);
        Write(look, list, {left, top}, text, name);
        if (line.Group != nullptr)
        {
            Count(look, {left + TextWidth(look, name) + 6.0F * look.Scale, from.y}, line.Group->Entries.size());
        }

        list.PopClipRect();
        if (hasEye)
        {
            Column(look, list, row, isHidden ? icon::EYE_OFF : icon::EYE,
                   isPicked ? look.Colours.OnAccent : look.Colours.Dim);
        }

        if (isPressed && line.Group != nullptr)
        {
            const auto [at, isNew] = Open.insert(line.Group->Group);
            if (!isNew)
            {
                Open.erase(at);
            }
        }
        else if (isPressed)
        {
            Picked = entry.Entity;
        }
    }

}  // namespace bfrost::editor
