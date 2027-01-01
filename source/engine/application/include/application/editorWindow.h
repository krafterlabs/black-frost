#pragma once

#include <application/debugReport.h>
#include <renderer/renderer.h>

#include <world/world.h>

namespace bfrost::application
{

    class EditorWindow
    {
    public:
        EditorWindow() = default;
        virtual ~EditorWindow() = default;

        EditorWindow(EditorWindow&&) = delete;

        virtual Extent2 PictureSize(Vec2 screen) const = 0;
        virtual bool IsTyping() const = 0;

        virtual EditorRequests TakeRequests()
        {
            return {};
        }

        virtual bool Draw(world::World& world, const DebugReport& report, u32 picture, const DebugPointer& pointer,
                          renderer::Renderer& renderer) = 0;
    };

}  // namespace bfrost::application
