#pragma once

#include <renderer/renderer.h>

#include <span>
#include <string>
#include <string_view>
#include <vector>

struct Placed
{
public:
    bfrost::Vec2 At{0.0F, 0.0F};
    bfrost::Vec2 Size{0.0F, 0.0F};
};

struct FakeScreen
{
public:
    bfrost::u32 Boxes = 0;
    bfrost::u32 Meshes = 0;
    bfrost::Vec2 Size{1280.0F, 720.0F};
    bfrost::u32 Uploads = 0;
    bool HasShaders = false;
    std::size_t FontBytes = 0;
    std::vector<std::string> Texts;
    std::vector<Placed> TextPlaces;
    std::vector<Placed> Rects;
    bfrost::u32 PixelUploads = 0;
    bfrost::usize InkedPixels = 0;
    std::size_t Corners = 0;
    std::size_t Indices = 0;
    std::vector<bfrost::Color> Tints;
    bfrost::Extent2 Picture;
    bool IsInPicture = false;
    bfrost::u32 BoxesInPicture = 0;
};

class FakeRenderer final : public bfrost::renderer::Renderer
{
public:
    explicit FakeRenderer(FakeScreen& screen) : Seen(screen) {}

    bfrost::u32 AddMesh(std::span<const bfrost::Vec3>, std::span<const bfrost::Color>) override
    {
        return ++Seen.Uploads;
    }

    bool SetFont(std::span<const unsigned char> font) override
    {
        Seen.FontBytes = font.size();
        return true;
    }

    bfrost::u32 AddImage(std::span<const unsigned char>) override
    {
        return 1;
    }

    void SetShaders(const bfrost::renderer::GameShaders& shaders) override
    {
        Seen.HasShaders = shaders.SurfaceCode != nullptr;
    }

    void BeginFrame(const bfrost::renderer::Camera&) override
    {
        Seen.Boxes = 0;
        Seen.Meshes = 0;
    }

    void DrawBox(const bfrost::Transform&, bfrost::Color) override
    {
        ++Seen.Boxes;
        Seen.BoxesInPicture += Seen.IsInPicture ? 1 : 0;
    }

    void DrawMesh(bfrost::u32, const bfrost::Transform&) override
    {
        ++Seen.Meshes;
    }

    void EndWorld() override {}

    bfrost::u32 SetPicture(bfrost::Extent2 size) override
    {
        Seen.Picture = size;
        Seen.IsInPicture = true;
        return 7;
    }

    void EndPicture() override
    {
        Seen.IsInPicture = false;
    }

    bfrost::f32 PixelDensity() const override
    {
        return 1.0F;
    }

    bfrost::Vec2 ScreenSize() const override
    {
        return Seen.Size;
    }

    void DrawText(std::string_view text, bfrost::Vec2 at, bfrost::f32 height, bfrost::Color) override
    {
        Seen.Texts.emplace_back(text);
        Seen.TextPlaces.push_back({at, {0.0F, height}});
    }

    void DrawRect(bfrost::Vec2 at, bfrost::Vec2 size, bfrost::Color) override
    {
        Seen.Rects.push_back({at, size});
    }

    void DrawImage(bfrost::u32, bfrost::Vec2, bfrost::Vec2) override {}

    bfrost::u32 SetPixels(bfrost::u32 image, bfrost::Extent2, std::span<const unsigned char> rgba) override
    {
        if (rgba.empty())
        {
            return 0;
        }

        ++Seen.PixelUploads;
        for (bfrost::usize alpha = 3; alpha < rgba.size(); alpha += 4)
        {
            Seen.InkedPixels += rgba[alpha] > 0 ? 1U : 0U;
        }

        return image == 0 ? Seen.PixelUploads : image;
    }

    void DrawTriangles(bfrost::u32, std::span<const bfrost::renderer::Corner> corners,
                       std::span<const bfrost::u16> indices, bfrost::Vec2, bfrost::Vec2) override
    {
        for (const bfrost::renderer::Corner& corner : corners)
        {
            Seen.Tints.push_back(corner.Tint);
        }

        Seen.Corners += corners.size();
        Seen.Indices += indices.size();
    }

    bfrost::renderer::FrameStats Stats() const override
    {
        return {.Meshes = Seen.Meshes, .Boxes = Seen.Boxes};
    }

    std::string_view Backend() const override
    {
        return "fake";
    }

    void EndFrame() override {}

private:
    FakeScreen& Seen;
};
