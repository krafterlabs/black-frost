#pragma once

#include "outline.h"

#include <array>
#include <string>
#include <vector>

namespace bfrost::editor
{

    class Hierarchy
    {
    public:
        void Show(world::World& world, f32 seconds);
        world::EntityId Selected() const;

        void Invalidate()
        {
            IsStale = true;
        }

    private:
        void Refresh(world::World& world, f32 seconds);
        void ShowRows();
        void ShowEntry(const OutlineEntry& entry);

    private:
        std::vector<OutlineRow> Rows;
        std::array<char, 64> Search{};
        std::string Searched;
        world::EntityId Picked;
        u32 Entities = 0;
        f32 Age = 0.0F;
        bool IsStale = true;
    };

}  // namespace bfrost::editor
