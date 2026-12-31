#include "hierarchy.h"

#include "entityKind.h"
#include "imgui/icons.h"

#include <algorithm>
#include <format>

namespace bfrost::editor
{
    namespace
    {
        constexpr f32 REFRESH_SECONDS = 0.5F;
        constexpr f32 EYE_WIDTH = 38.0F;

        void Column(const Look& look, ImDrawList& list, const Box& row, const char* glyph, u32 colour)
        {
            const f32 left = row.To.x - EYE_WIDTH * look.Scale;
            list.AddLine({left, row.From.y}, {left, row.To.y}, Paint(look.Colours.Edge), look.Scale);
            Write(look, list,
                  {left + (EYE_WIDTH * look.Scale - TextWidth(look, glyph, look.Small)) * 0.5F,
                   Centred(look, row.From.y, look.Sizes.RowHeight, look.Small)},
                  colour, glyph, look.Small);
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

        void ShowSearch(const Look& look, u32 entities, std::span<char> search)
        {
            std::array<char, 48> hint{};
            std::format_to_n(hint.data(), hint.size() - 1, "Search {} entities", entities);
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const f32 side = std::max(look.Sizes.Padding - 2.0F, 0.0F) * look.Scale;
            const ImVec2 at{from.x + side, from.y + 5.0F * look.Scale};
            const f32 width = ImGui::GetContentRegionAvail().x - side * 2.0F;
            ImGui::SetCursorScreenPos(at);
            SearchField(look, hint.data(), search, width, 26.0F * look.Scale);
            const std::array<char, 8> key{"\u2318F"};
            Keycap(look, *ImGui::GetWindowDrawList(),
                   {at.x + width - KeycapWidth(look, key.data()) - 6.0F * look.Scale, at.y + 5.0F * look.Scale},
                   key.data());
            ImGui::SetCursorScreenPos({from.x, from.y + 36.0F * look.Scale});
        }
    }  // namespace

    void Hierarchy::Show(const Look& look, world::World& world, f32 seconds)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0.0F, 0.0F});
        ShowSearch(look, world.Size(), Search);
        Refresh(world, seconds);
        ShowHead(look);
        if (ImGui::BeginChild("rows"))
        {
            ShowRows(look, world);
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();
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
                Lines.push_back({.Group = nullptr, .Entry = &row.Entries.front()});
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

    void Hierarchy::ShowRows(const Look& look, world::World& world)
    {
        Flatten();
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(Lines.size()), look.Sizes.RowHeight * look.Scale);
        while (clipper.Step())
        {
            for (int at = clipper.DisplayStart; at < clipper.DisplayEnd; ++at)
            {
                ShowRow(look, world, Lines[static_cast<usize>(at)], at);
            }
        }
    }

    void Hierarchy::ShowRow(const Look& look, world::World& world, const Line& line, int number)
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
        ImGui::SameLine();
        ImGui::InvisibleButton("eye", {EYE_WIDTH * look.Scale, look.Sizes.RowHeight * look.Scale});
        NotBuiltTip();
        ImGui::PopID();

        ImDrawList& list = *ImGui::GetWindowDrawList();
        if (isPicked)
        {
            Fill(list, row, look.Colours.Accent);
        }
        else if (isHovered)
        {
            Fill(list, row, look.Colours.Hover);
        }
        else if (number % 2 == 0)
        {
            list.AddRectFilled(row.From, row.To, Paint(look.Colours.Text, 0.02F));
        }

        const world::Shape* shape = world.Find<world::Shape>(entry.Entity);
        const bool isHidden = line.Group == nullptr && shape != nullptr && shape->IsHidden;
        const EntityKind kind = KindOf(look, world, entry.Entity);
        const u32 text = isPicked ? look.Colours.OnAccent : isHidden ? look.Colours.Dim : look.Colours.Text;
        const f32 top = Centred(look, from.y, look.Sizes.RowHeight, look.Text);
        f32 left = from.x + (look.Sizes.Padding + (line.IsInside ? 16.0F : 0.0F)) * look.Scale;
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
            std::array<char, 16> count{};
            std::format_to_n(count.data(), count.size() - 1, "{}", line.Group->Entries.size());
            left += TextWidth(look, name) + 6.0F * look.Scale;
            const f32 room = TextWidth(look, count.data(), look.Tag) + 12.0F * look.Scale;
            const f32 pill = Centred(look, from.y, look.Sizes.RowHeight, 14.0F);
            Fill(list, {{left, pill}, {left + room, pill + 14.0F * look.Scale}}, look.Colours.Hover, 7.0F * look.Scale);
            Write(look, list, {left + 6.0F * look.Scale, Centred(look, from.y, look.Sizes.RowHeight, look.Tag)},
                  look.Colours.Soft, count.data(), look.Tag);
        }

        list.PopClipRect();
        if (line.Group == nullptr)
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
