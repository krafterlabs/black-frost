#include "gateMarkers.h"

#include "view/models.h"

namespace rimerun
{
    using bfrost::usize;

    void GateMarkers::Start(bfrost::application::GameContext& context, const Race& race)
    {
        const Model next = NextGateModel();
        const Model other = OtherGateModel();
        Next = {context.Renderer.AddMesh(next.Corners, next.Tints)};
        Other = {context.Renderer.AddMesh(other.Corners, other.Tints)};
        for (usize gate = 0; gate < GATE_COUNT; ++gate)
        {
            const Gate& at = race.Gates()[gate];
            Gates[gate] = context.World.Create();
            context.World.Add<bfrost::Transform>(Gates[gate], {at.Centre, at.Attitude(), bfrost::Vec3{1.0F}});
            context.World.Add<bfrost::world::Shape>(Gates[gate], {.Tint = {}, .Model = Other});
        }
    }

    void GateMarkers::ShowRace(bfrost::world::World& world, usize passed)
    {
        for (usize gate = 0; gate < GATE_COUNT; ++gate)
        {
            Set(world, gate, gate == passed ? Next : Other, gate < passed);
        }
    }

    void GateMarkers::ShowAll(bfrost::world::World& world)
    {
        for (usize gate = 0; gate < GATE_COUNT; ++gate)
        {
            Set(world, gate, Other, false);
        }
    }

    void GateMarkers::Hide(bfrost::world::World& world)
    {
        for (usize gate = 0; gate < GATE_COUNT; ++gate)
        {
            Set(world, gate, Other, true);
        }
    }

    void GateMarkers::Set(bfrost::world::World& world, usize gate, bfrost::world::ModelId model, bool isHidden)
    {
        bfrost::world::Shape& shape = *world.Find<bfrost::world::Shape>(Gates[gate]);
        shape.Model = model;
        shape.IsHidden = isHidden;
    }

}  // namespace rimerun
