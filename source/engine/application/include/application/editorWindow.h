#pragma once

#include <application/debugWindow.h>
#include <renderer/renderer.h>

#include <world/world.h>

#include <memory>

namespace bfrost::application
{

    class EditorWindow
    {
    public:
        EditorWindow() = default;
        virtual ~EditorWindow() = default;

        EditorWindow(EditorWindow&&) = delete;

        static std::unique_ptr<EditorWindow> Create(const DebugStyle& style = {});

        virtual Extent2 PictureSize(Vec2 screen) const = 0;
        virtual world::EntityId Selected() const = 0;
        virtual bool Draw(world::World& world, u32 picture, const DebugPointer& pointer, Vec2 screen, f32 seconds,
                          renderer::Renderer& renderer) = 0;
    };

}  // namespace bfrost::application
