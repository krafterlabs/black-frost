#pragma once

#include <application/debugWindow.h>
#include <base/config/config.h>
#include <renderer/renderer.h>

#include <world/world.h>

#include <memory>

namespace bfrost::application
{

    struct EditorSettings
    {
    public:
        f32 LeftWidth = 0.2F;
        f32 HierarchyHeight = 0.45F;
        f32 BottomHeight = 0.27F;
        f32 FontSize = 15.0F;
        u32 LogLines = 500;
    };

    EditorSettings ReadEditorSettings(const Config& settings);

    class EditorWindow
    {
    public:
        EditorWindow() = default;
        virtual ~EditorWindow() = default;

        EditorWindow(EditorWindow&&) = delete;

        static std::unique_ptr<EditorWindow> Create(const DebugStyle& style = {}, const EditorSettings& settings = {});

        virtual Extent2 PictureSize(Vec2 screen) const = 0;
        virtual world::EntityId Selected() const = 0;
        virtual bool IsTyping() const = 0;
        virtual bool Draw(world::World& world, u32 picture, const DebugPointer& pointer, Vec2 screen, f32 seconds,
                          renderer::Renderer& renderer) = 0;
    };

}  // namespace bfrost::application
