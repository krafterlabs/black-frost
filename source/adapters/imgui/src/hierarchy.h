#pragma once

#include <application/outline.h>

#include <array>
#include <string>
#include <vector>

namespace bfrost::imgui
{

    class Hierarchy
    {
    public:
        void Show(world::World& world, f32 seconds);
        world::EntityId Selected() const;

    private:
        void Refresh(world::World& world, f32 seconds);
        void ShowRows();
        void ShowEntry(const application::OutlineEntry& entry);

    private:
        std::vector<application::OutlineRow> Rows;
        std::array<char, 64> Search{};
        std::string Searched;
        world::EntityId Picked;
        u32 Entities = 0;
        f32 Age = 0.0F;
        bool IsStale = true;
    };

}  // namespace bfrost::imgui
