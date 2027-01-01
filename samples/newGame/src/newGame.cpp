#include "newGame.h"

namespace newgame
{
    namespace
    {
        class NewGame final : public bfrost::application::Game
        {
        public:
            void OnStart(bfrost::application::GameContext& context) override
            {
                const bfrost::world::EntityId box = context.World.Create();
                context.World.Add<bfrost::world::Name>(box, {"Box"});
                context.World.Add<bfrost::Transform>(box, {});
                context.World.Add<bfrost::world::Shape>(box, {});
            }

            void OnUpdate(bfrost::application::GameContext& context, bfrost::f32) override
            {
                context.Camera.Position = {4.0F, 3.0F, 6.0F};
                context.Camera.Target = {0.0F, 0.0F, 0.0F};
            }
        };
    }  // namespace

    std::unique_ptr<bfrost::application::Game> CreateGame()
    {
        return std::make_unique<NewGame>();
    }

}  // namespace newgame
