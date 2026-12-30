#include "debugPanel.h"
#include "host.h"

#include <application/debugWindow.h>

namespace bfrost::imgui
{
    namespace
    {
        class ImguiWindow final : public application::DebugWindow
        {
        public:
            explicit ImguiWindow(const application::DebugStyle& style) : Layer(style), Scale(style.Scale) {}

            bool Draw(const application::DebugReport& report, const application::DebugPointer& pointer,
                      renderer::Renderer& renderer) override
            {
                Layer.Begin(pointer, report.Screen, report.FrameSeconds);
                Panel.Show(report, Scale);
                return Layer.End(renderer);
            }

        private:
            Host Layer;
            DebugPanel Panel;
            f32 Scale;
        };
    }  // namespace

}  // namespace bfrost::imgui

namespace bfrost::application
{

    std::unique_ptr<DebugWindow> DebugWindow::Create(const DebugStyle& style)
    {
        return std::make_unique<imgui::ImguiWindow>(style);
    }

}  // namespace bfrost::application
