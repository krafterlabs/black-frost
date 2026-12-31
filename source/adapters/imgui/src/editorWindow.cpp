#include "host.h"

#include <application/editorWindow.h>
#include <base/diagnostics/log.h>

#include <imgui.h>

#include <algorithm>
#include <array>
#include <format>
#include <string>
#include <utility>
#include <vector>

namespace bfrost::imgui
{
    namespace
    {
        constexpr f32 LIST_WIDTH = 212.0F;
        constexpr f32 INSPECTOR_WIDTH = 272.0F;
        constexpr f32 LOG_HEIGHT = 184.0F;

        constexpr ImGuiWindowFlags PANEL = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                                           ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
                                           ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoBringToFrontOnFocus;

        bool BeginPanel(const char* title, ImVec2 at, ImVec2 size, ImGuiWindowFlags flags = PANEL)
        {
            ImGui::SetNextWindowPos(at);
            ImGui::SetNextWindowSize(size);
            return ImGui::Begin(title, nullptr, flags);
        }

        void ShowVector(const char* name, const Vec3& value)
        {
            ImGui::Text("%s  %.2f, %.2f, %.2f", name, static_cast<double>(value.x), static_cast<double>(value.y),
                        static_cast<double>(value.z));
        }

        void ShowComponents(world::World& world, world::EntityId entity)
        {
            if (const Transform* transform = world.Find<Transform>(entity))
            {
                ImGui::SeparatorText("Transform");
                ShowVector("Position", transform->Position);
                ShowVector("Rotation", glm::degrees(glm::eulerAngles(transform->Rotation)));
                ShowVector("Scale", transform->Scale);
            }

            if (const world::Shape* shape = world.Find<world::Shape>(entity))
            {
                ImGui::SeparatorText("Shape");
                ImGui::Text("Model  %u", shape->Model.Index);
                ImGui::Text("Tint  %d, %d, %d, %d", shape->Tint.R, shape->Tint.G, shape->Tint.B, shape->Tint.A);
                ImGui::Text("Hidden  %s", shape->IsHidden ? "yes" : "no");
            }
        }

        class ImguiEditor final : public application::EditorWindow
        {
        public:
            explicit ImguiEditor(const application::DebugStyle& style) : Layer(style) {}

            Extent2 PictureSize(Vec2 screen) const override
            {
                return {static_cast<u32>(std::max(screen.x - LIST_WIDTH - INSPECTOR_WIDTH, 1.0F)),
                        static_cast<u32>(std::max(screen.y - LOG_HEIGHT, 1.0F))};
            }

            world::EntityId Selected() const override
            {
                return Picked;
            }

            bool Draw(world::World& world, u32 picture, const application::DebugPointer& pointer, Vec2 screen,
                      f32 seconds, renderer::Renderer& renderer) override
            {
                Layer.Begin(pointer, screen, seconds);
                const Extent2 size = PictureSize(screen);
                const ImVec2 middle{static_cast<f32>(size.Width), static_cast<f32>(size.Height)};
                ShowPicture(picture, middle);
                ShowEntities(world, middle.y);
                ShowInspector(world, {LIST_WIDTH + middle.x, 0.0F}, middle.y);
                ShowLog({0.0F, middle.y}, {screen.x, LOG_HEIGHT});
                return Layer.End(renderer);
            }

        private:
            static void ShowPicture(u32 picture, ImVec2 size)
            {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0F, 0.0F});
                ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0F);
                BeginPanel("Game", {LIST_WIDTH, 0.0F}, size,
                           PANEL | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                               ImGuiWindowFlags_NoBackground);
                if (picture != 0)
                {
                    ImGui::Image(static_cast<ImTextureID>(picture), size);
                }

                ImGui::End();
                ImGui::PopStyleVar(2);
            }

            void ShowEntities(const world::World& world, f32 height)
            {
                if (BeginPanel("Entities", {0.0F, 0.0F}, {LIST_WIDTH, height}))
                {
                    world.EachAlive(
                        [this](world::EntityId entity)
                        {
                            std::array<char, 32> label{};
                            std::format_to_n(label.data(), label.size() - 1, "Entity {}", entity.Index);
                            if (ImGui::Selectable(label.data(), entity == Picked))
                            {
                                Picked = entity;
                            }
                        });
                }

                ImGui::End();
            }

            void ShowInspector(world::World& world, ImVec2 at, f32 height) const
            {
                if (BeginPanel("Inspector", at, {INSPECTOR_WIDTH, height}))
                {
                    if (world.IsAlive(Picked))
                    {
                        ShowComponents(world, Picked);
                    }
                    else
                    {
                        ImGui::TextUnformatted("Click an entity to see it here.");
                    }
                }

                ImGui::End();
            }

            void ShowLog(ImVec2 at, ImVec2 size)
            {
                if (BeginPanel("Log", at, size))
                {
                    const u64 written = Log::Instance().Written();
                    const bool hasNewLines = std::exchange(Read, written) != written;
                    if (hasNewLines)
                    {
                        Lines = Log::Instance().Lines();
                    }

                    const bool isAtEnd = ImGui::GetScrollY() >= ImGui::GetScrollMaxY();
                    for (const std::string& line : Lines)
                    {
                        ImGui::TextUnformatted(line.data(), line.data() + line.size());
                    }

                    if (hasNewLines && isAtEnd)
                    {
                        ImGui::SetScrollHereY(1.0F);
                    }
                }

                ImGui::End();
            }

        private:
            Host Layer;
            world::EntityId Picked;
            std::vector<std::string> Lines;
            u64 Read = 0;
        };
    }  // namespace

}  // namespace bfrost::imgui

namespace bfrost::application
{

    std::unique_ptr<EditorWindow> EditorWindow::Create(const DebugStyle& style)
    {
        return std::make_unique<imgui::ImguiEditor>(style);
    }

}  // namespace bfrost::application
