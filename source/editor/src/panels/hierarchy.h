#pragma once

#include "imgui/widgets.h"
#include "outline.h"

#include <application/commands.h>

#include <array>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace bfrost::editor
{

    struct Adoption
    {
    public:
        world::EntityId Child;
        world::EntityId Parent;
    };

    class Hierarchy
    {
    public:
        void Show(const Look& look, world::World& world, f32 seconds, application::Commands& commands);
        world::EntityId Selected() const;
        void Select(world::EntityId entity);
        void SelectStep(world::World& world, i32 step);
        void Find();
        std::optional<Adoption> TakeDrop();

        void Invalidate()
        {
            IsStale = true;
        }

    private:
        struct Line
        {
        public:
            const OutlineRow* Group = nullptr;
            const OutlineEntry* Entry = nullptr;
            bool IsInside = false;
        };

        void Refresh(world::World& world, f32 seconds);
        void Flatten();
        void Drag(const OutlineEntry& entry);
        void Reveal(const Look& look);
        void ShowRows(const Look& look, world::World& world, application::Commands& commands);
        void ShowRow(const Look& look, world::World& world, const Line& line, int number,
                     application::Commands& commands);

    private:
        std::vector<OutlineRow> Rows;
        std::vector<Line> Lines;
        std::set<std::string, std::less<>> Open;
        std::array<char, 64> Search{};
        std::string Searched;
        world::EntityId Picked;
        std::optional<Adoption> Dropped;
        u32 Entities = 0;
        f32 Age = 0.0F;
        bool IsStale = true;
        bool IsFindWanted = false;
        bool IsRevealWanted = false;
    };

}  // namespace bfrost::editor
