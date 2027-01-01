#pragma once

#include <application/debugReport.h>
#include <renderer/renderer.h>

#include <world/world.h>

#include <optional>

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

        virtual std::optional<f32> UpdateSeconds(f32 elapsed)
        {
            return elapsed;
        }

        virtual EditorRequests TakeRequests()
        {
            return {};
        }

        virtual std::optional<renderer::Camera> ViewCamera(const renderer::Camera&)
        {
            return std::nullopt;
        }

        virtual bool Draw(world::World& world, const DebugReport& report, u32 picture, const DebugPointer& pointer,
                          renderer::Renderer& renderer) = 0;
    };

}  // namespace bfrost::application
