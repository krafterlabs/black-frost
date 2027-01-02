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

    struct Corner
    {
    public:
        Vec2 At{0.0F, 0.0F};
        Vec2 Uv{0.0F, 0.0F};
        Color Tint{};
    };

    struct FrameStats
    {
    public:
        u64 Triangles = 0;
        u32 Meshes = 0;
        u32 Boxes = 0;
        u32 LoadedMeshes = 0;
        u32 LoadedImages = 0;
    };

    class Renderer
    {
    public:
        Renderer() = default;
        virtual ~Renderer() = default;

        Renderer(Renderer&&) = delete;

        static std::unique_ptr<Renderer> Create();

        virtual u32 AddMesh(std::span<const Vec3> corners, std::span<const Color> tints) = 0;
        virtual u32 AddImage(std::span<const unsigned char> picture) = 0;
        virtual void SetShaders(const GameShaders& shaders) = 0;

        virtual bool SetFont(std::span<const unsigned char>)
        {
            return false;
        }

        virtual u32 SetPicture(Extent2)
        {
            return 0;
        }

        virtual void EndPicture() {}

        virtual void BeginFrame(const Camera& camera) = 0;
        virtual void DrawBox(const Transform& transform, Color tint) = 0;
        virtual void DrawMesh(u32 mesh, const Transform& transform) = 0;
        virtual void EndWorld() = 0;

        virtual Vec2 ScreenSize() const = 0;
        virtual f32 PixelDensity() const = 0;
        virtual void DrawText(std::string_view text, Vec2 at, f32 height, Color tint) = 0;
        virtual void DrawRect(Vec2 at, Vec2 size, Color tint) = 0;
        virtual void DrawImage(u32 image, Vec2 at, Vec2 size) = 0;
        virtual u32 SetPixels(u32 image, Extent2 size, std::span<const unsigned char> rgba) = 0;
        virtual void DrawTriangles(u32 image, std::span<const Corner> corners, std::span<const u16> indices,
                                   Vec2 clipAt, Vec2 clipSize) = 0;
        virtual FrameStats Stats() const = 0;
        virtual std::string_view Backend() const = 0;
        virtual void EndFrame() = 0;
    };

}  // namespace bfrost::renderer
