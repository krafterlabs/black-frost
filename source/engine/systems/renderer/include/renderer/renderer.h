#pragma once

#include <math/types/transform.h>

#include <memory>
#include <span>
#include <string_view>

namespace bfrost::renderer
{

    struct Camera
    {
    public:
        Vec3 Position{0.0F, 0.0F, 20.0F};
        Vec3 Target{0.0F};
        Vec3 Up{0.0F, 1.0F, 0.0F};
        f32 FieldOfView = 45.0F;
        Color Clear;
        f32 Near = 0.5F;
        f32 Far = 8000.0F;
    };

    struct GameShaders
    {
    public:
        const char* SurfaceCode = nullptr;
        const char* BackgroundCode = nullptr;
        std::span<const Vec4> Values;
    };

    struct ImagePlacement
    {
    public:
        Vec2 Centre{0.0F, 0.0F};
        Vec2 Size{0.0F, 0.0F};
        f32 Degrees = 0.0F;
        f32 Opacity = 1.0F;
        f32 Top = 0.0F;
        f32 Bottom = 1.0F;
    };

    class Renderer
    {
    public:
        Renderer() = default;
        virtual ~Renderer() = default;

        Renderer(Renderer&&) = delete;

        static std::unique_ptr<Renderer> Create();

        virtual u32 AddMesh(std::span<const Vec3> corners, std::span<const Color> tints) = 0;
        virtual u32 AddImage(std::span<const unsigned char> png) = 0;
        virtual void SetShaders(const GameShaders& shaders) = 0;

        virtual void BeginFrame(const Camera& camera) = 0;
        virtual void DrawBox(const Transform& transform, Color tint) = 0;
        virtual void DrawMesh(u32 mesh, const Transform& transform) = 0;
        virtual void EndWorld() = 0;

        virtual Vec2 ScreenSize() const = 0;
        virtual void DrawText(std::string_view text, Vec2 at, f32 height, Color tint) = 0;
        virtual void DrawRect(Vec2 at, Vec2 size, Color tint) = 0;
        virtual void DrawImage(u32 image, const ImagePlacement& placement) = 0;
        virtual void EndFrame() = 0;
    };

}  // namespace bfrost::renderer
