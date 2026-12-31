#include "properties.h"

#include "outline.h"

#include <imgui.h>

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <string>

namespace bfrost::editor
{
    namespace
    {
        void Label(const char* name)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(name);
            ImGui::TableNextColumn();
        }

        bool Drag(const char* name, Vec3& value, f32 speed)
        {
            Label(name);
            ImGui::SetNextItemWidth(-1.0F);
            ImGui::PushID(name);
            const bool isChanged = ImGui::DragFloat3("##value", glm::value_ptr(value), speed, 0.0F, 0.0F, "%.2f");
            ImGui::PopID();
            return isChanged;
        }

        bool BeginSection(const char* title)
        {
            ImGui::PushStyleColor(ImGuiCol_Header, ImGui::GetStyleColorVec4(ImGuiCol_HeaderHovered));
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImGui::GetStyleColorVec4(ImGuiCol_HeaderHovered));
            const bool isOpen = ImGui::CollapsingHeader(title, ImGuiTreeNodeFlags_DefaultOpen);
            ImGui::PopStyleColor(2);
            if (!isOpen || !ImGui::BeginTable(title, 2))
            {
                return false;
            }

            ImGui::TableSetupColumn("name", ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("Position ").x);
            ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch);
            return true;
        }
    }  // namespace

    void Properties::Show(world::World& world, world::EntityId entity, application::Commands& commands, bool isRunning)
    {
        if (!world.IsAlive(entity))
        {
            ImGui::TextDisabled("Click an entity to see it here.");
            return;
        }

        if (entity != Shown)
        {
            Shown = entity;
            Dragged = 0;
            IsTurning = false;
            IsNaming = false;
        }

        if (!ImGui::IsAnyItemActive())
        {
            Dragged = 0;
        }

        ImGui::PushID(static_cast<int>(entity.Index));
        ShowName(world, entity, commands);
        if (isRunning)
        {
            ImGui::TextDisabled("The game is running and may overwrite edits.");
        }

        if (const Transform* transform = world.Find<Transform>(entity); transform && BeginSection("Transform"))
        {
            ShowTransform(*transform, entity, commands);
            ImGui::EndTable();
        }

        if (const world::Shape* shape = world.Find<world::Shape>(entity); shape && BeginSection("Shape"))
        {
            ShowShape(*shape, entity, commands);
            ImGui::EndTable();
        }

        ImGui::PopID();
    }

    void Properties::ShowName(world::World& world, world::EntityId entity, application::Commands& commands)
    {
        const world::Name* name = world.Find<world::Name>(entity);
        const std::string current = name != nullptr ? name->Text : std::string{};
        if (!IsNaming)
        {
            Text = {};
            current.copy(Text.data(), Text.size() - 1);
        }

        ImGui::SetNextItemWidth(-1.0F);
        ImGui::InputTextWithHint("##name", NameOf(world, entity).c_str(), Text.data(), Text.size());
        IsNaming = ImGui::IsItemActive();
        if (ImGui::IsItemDeactivatedAfterEdit())
        {
            commands.Post({entity, world::Name{Text.data()}});
        }
    }

    void Properties::ShowTransform(const Transform& transform, world::EntityId entity, application::Commands& commands)
    {
        Transform edited = transform;
        if (!IsTurning)
        {
            Angles = glm::degrees(glm::eulerAngles(transform.Rotation));
        }

        if (Drag("Position", edited.Position, 0.1F))
        {
            commands.Post({entity, edited, IsContinuing(ImGui::GetItemID())});
        }

        const bool isTurned = Drag("Rotation", Angles, 0.5F);
        IsTurning = ImGui::IsItemActive();
        if (isTurned)
        {
            edited.Rotation = Quat{glm::radians(Angles)};
            commands.Post({entity, edited, IsContinuing(ImGui::GetItemID())});
        }

        if (Drag("Scale", edited.Scale, 0.01F))
        {
            commands.Post({entity, edited, IsContinuing(ImGui::GetItemID())});
        }
    }

    void Properties::ShowShape(const world::Shape& shape, world::EntityId entity, application::Commands& commands)
    {
        world::Shape edited = shape;
        Label("Hidden");
        if (ImGui::Checkbox("##hidden", &edited.IsHidden))
        {
            commands.Post({entity, edited});
        }

        Label("Model");
        if (shape.Model.Index != 0)
        {
            ImGui::Text("%u", shape.Model.Index);
            return;
        }

        ImGui::TextUnformatted("Box");
        Label("Tint");
        std::array<f32, 4> tint{static_cast<f32>(shape.Tint.R) / 255.0F, static_cast<f32>(shape.Tint.G) / 255.0F,
                                static_cast<f32>(shape.Tint.B) / 255.0F, static_cast<f32>(shape.Tint.A) / 255.0F};
        ImGui::SetNextItemWidth(-1.0F);
        if (ImGui::ColorEdit4("##tint", tint.data()))
        {
            const auto byte = [](f32 part)
            {
                return static_cast<u8>(std::clamp(part, 0.0F, 1.0F) * 255.0F + 0.5F);
            };

            edited.Tint = {byte(tint[0]), byte(tint[1]), byte(tint[2]), byte(tint[3])};
            commands.Post({entity, edited, IsContinuing(ImGui::GetID("##tint"))});
        }
    }

    bool Properties::IsContinuing(u32 field)
    {
        const bool isSame = Dragged == field;
        Dragged = field;
        return isSame;
    }

}  // namespace bfrost::editor
