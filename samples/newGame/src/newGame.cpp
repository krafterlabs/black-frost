#include "newGame.h"

namespace newgame
{
    namespace
    {
        constexpr bfrost::f32 SPEED = 4.0F;

        class NewGame final : public bfrost::application::Game
        {
        public:
            void OnStart(bfrost::application::GameContext& context) override
            {
                using bfrost::platform::Button;
                Move = context.Input.AddAxis({{Button::Left, Button::Right}, {Button::A, Button::D}});
                Box = context.World.Create();
                context.World.Add<bfrost::world::Name>(Box, {"Box"});
                context.World.Add<bfrost::Transform>(Box, {});
                bfrost::world::Shape shape;
                shape.Tint = {64, 200, 180, 255};
                context.World.Add<bfrost::world::Shape>(Box, shape);
                context.Camera.Position = {4.0F, 3.0F, 6.0F};
                context.Camera.Target = {0.0F, 0.0F, 0.0F};
                context.Camera.Clear = {24, 28, 36, 255};
            }

            void OnUpdate(bfrost::application::GameContext& context, bfrost::f32 seconds) override
            {
                if (bfrost::Transform* place = context.World.Find<bfrost::Transform>(Box))
                {
                    place->Position.x += context.Input.Axis(Move) * SPEED * seconds;
                }
            }

            void OnDrawHud(bfrost::application::Hud& hud) override
            {
                hud.Text(bfrost::application::Anchor::TopLeft, {1.0F, 1.0F}, 1.5F, "New game: arrows or A and D",
                         {255, 255, 255, 255});
            }

        private:
            bfrost::application::ActionId Move;
            bfrost::world::EntityId Box;
        };
    }  // namespace

    std::unique_ptr<bfrost::application::Game> CreateGame()
    {
        return std::make_unique<NewGame>();
    }

}  // namespace newgame

namespace bfrost::application
{

    std::unique_ptr<Game> CreateGame()
    {
        return newgame::CreateGame();
    }

}  // namespace bfrost::application
