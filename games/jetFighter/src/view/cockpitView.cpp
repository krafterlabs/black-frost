#include "view/cockpitView.h"

#include "view/chaseCamera.h"
#include "view/cockpitModels.h"

namespace rimerun
{
    using bfrost::Transform;

    namespace
    {
        constexpr bfrost::f32 SEATED_WITHIN = 0.5F;
    }  // namespace

    void CockpitView::Start(bfrost::application::GameContext& context)
    {
        const Model model = CockpitModel();
        Frame = context.World.Create();
        context.World.Add<Transform>(Frame, {});
        context.World.Add<bfrost::world::Name>(Frame, {"Cockpit"});
        context.World.Add<bfrost::world::Shape>(
            Frame, {.Tint = {}, .Model = context.Models.Add(model.Corners, model.Tints), .IsHidden = true});
    }

    void CockpitView::Show(bfrost::world::World& world, const Flight& jet, const bfrost::renderer::Camera& camera,
                           bool isFlying)
    {
        const bfrost::Vec3 eye = CockpitEye(jet);
        const bool isSeated = isFlying && !jet.IsCrashed() && glm::length(camera.Position - eye) < SEATED_WITHIN;
        *world.Find<Transform>(Frame) = {eye, jet.Attitude(), bfrost::Vec3{1.0F}};
        world.Find<bfrost::world::Shape>(Frame)->IsHidden = !isSeated;
    }

}  // namespace rimerun
