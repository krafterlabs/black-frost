#include "entityKind.h"

#include "imgui/icons.h"

namespace bfrost::editor
{

    EntityKind KindOf(const Look& look, world::World& world, world::EntityId entity)
    {
        const world::Shape* shape = world.Find<world::Shape>(entity);
        if (shape == nullptr)
        {
            return {.Icon = icon::DOT, .Colour = look.Colours.Soft};
        }

        return shape->Model.Index == 0 ? EntityKind{.Icon = icon::BOX, .Colour = look.Colours.Gate}
                                       : EntityKind{.Icon = icon::CUBE, .Colour = look.Colours.Model};
    }

}  // namespace bfrost::editor
