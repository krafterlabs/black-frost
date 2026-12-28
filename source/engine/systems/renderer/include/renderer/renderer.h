#pragma once

#include <math/types/transform.h>

#include <memory>

namespace bfrost::renderer {

    struct Camera {
    public:
        Vec3 Position{0.0F, 0.0F, 20.0F};
        Vec3 Target{0.0F};
        f32 FieldOfView = 45.0F;
    };

    class Renderer {
    public:
        [[nodiscard]] static std::unique_ptr<Renderer> Create();

        Renderer() = default;
        virtual ~Renderer() = default;

        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;
        Renderer(Renderer&&) = delete;
        Renderer& operator=(Renderer&&) = delete;

        virtual void BeginFrame(Color clear, const Camera& camera) = 0;
        virtual void DrawBox(const Transform& transform, Color tint) = 0;
        virtual void EndFrame() = 0;
    };

}  // namespace bfrost::renderer
