#include <runtime/run.h>

#include <engine.h>

#include <memory>

namespace {
    constexpr bfrost::f32 JET_SPEED = 8.0F;

    struct Steered {
    public:
        bfrost::f32 Speed = 0.0F;
    };

    class JetFighter final : public bfrost::application::Game {
    public:
        void OnStart(bfrost::application::GameContext& context) override {
            using bfrost::platform::Key;
            using bfrost::platform::PadAxis;
            using bfrost::platform::PadButton;

            context.Background = {110, 170, 230};
            MoveX = context.Input.AddAxis({{{Key::A, Key::D}, {Key::Left, Key::Right}},
                                           {{PadButton::DpadLeft, PadButton::DpadRight}},
                                           {PadAxis::LeftX}});
            MoveY = context.Input.AddAxis({{{Key::S, Key::W}, {Key::Down, Key::Up}},
                                           {{PadButton::DpadDown, PadButton::DpadUp}},
                                           {PadAxis::LeftY}});
            AddBox(context, {0.0F, -7.0F, 0.0F}, {40.0F, 1.0F, 4.0F}, {70, 120, 60});
            const bfrost::scene::EntityId jet = AddBox(context, {0.0F, 0.0F, 0.0F}, {3.0F, 0.8F, 1.0F}, {90, 90, 100});
            context.SceneWorld.Add<Steered>(jet, {JET_SPEED});
        }

        void OnUpdate(bfrost::application::GameContext& context, bfrost::f32 seconds) override {
            context.SceneWorld.Each<bfrost::Transform, Steered>([&context, this, seconds](bfrost::scene::EntityId,
                                                                                          bfrost::Transform& transform,
                                                                                          const Steered& steered) {
                transform.Position.x += context.Input.Axis(MoveX) * steered.Speed * seconds;
                transform.Position.y += context.Input.Axis(MoveY) * steered.Speed * seconds;
            });
        }

    private:
        static bfrost::scene::EntityId AddBox(bfrost::application::GameContext& context, const bfrost::Vec3& position,
                                              const bfrost::Vec3& size, bfrost::Color tint) {
            const bfrost::scene::EntityId box = context.SceneWorld.Create();
            bfrost::Transform transform;
            transform.Position = position;
            transform.Scale = size;
            context.SceneWorld.Add<bfrost::Transform>(box, transform);
            context.SceneWorld.Add<bfrost::scene::Shape>(box, {tint});
            return box;
        }

    private:
        bfrost::application::ActionId MoveX;
        bfrost::application::ActionId MoveY;
    };
}  // namespace

int main() {
    return bfrost::runtime::Run("Blackfrost jet fighter", std::make_unique<JetFighter>());
}
