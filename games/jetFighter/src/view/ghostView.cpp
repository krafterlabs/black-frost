#include "view/ghostView.h"

#include "view/cockpitModels.h"

namespace rimerun
{
    using bfrost::Transform;

    namespace
    {
        constexpr bfrost::f32 CLEAR_OF_THE_PLAYER = 16.0F;
    }  // namespace

    void GhostView::Start(bfrost::application::GameContext& context)
    {
        const Model model = GhostModel();
        Phantom = context.World.Create();
        context.World.Add<Transform>(Phantom, {});
        context.World.Add<bfrost::world::Name>(Phantom, {"Ghost jet"});
        context.World.Add<bfrost::world::Shape>(
            Phantom, {.Tint = {}, .Model = context.Models.Add(model.Corners, model.Tints), .IsHidden = true});
    }

    void GhostView::Show(bfrost::world::World& world, const Flight& jet, const Race* run)
    {
        bfrost::world::Shape& shape = *world.Find<bfrost::world::Shape>(Phantom);
        shape.IsHidden = true;
        if (run == nullptr)
        {
            return;
        }

        const GhostPose own{jet.Now().Position, jet.Attitude()};
        if (run->IsFinished())
        {
            Fastest.Finish(run->Seconds(), own, run->Seconds() <= run->Best().value_or(run->Seconds()));
            return;
        }

        Fastest.Record(run->Seconds(), own);
        const std::optional<GhostPose> pose = Fastest.At(run->Seconds());
        if (pose && glm::length(pose->Position - own.Position) > CLEAR_OF_THE_PLAYER)
        {
            *world.Find<Transform>(Phantom) = {pose->Position, pose->Attitude, bfrost::Vec3{1.0F}};
            shape.IsHidden = false;
        }
    }

}  // namespace rimerun
