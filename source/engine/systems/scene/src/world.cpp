#include <scene/world.h>

namespace bfrost::scene {

    EntityId World::Create() {
        return {EntityCount++};
    }

    u32 World::NextTypeIndex() {
        static u32 next = 0;
        return next++;
    }

}  // namespace bfrost::scene
