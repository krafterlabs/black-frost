#include "properties.h"

#include <application/outline.h>

#include <imgui.h>

#include <array>
#include <format>
#include <string>

namespace bfrost::imgui
{
    namespace
    {
        using Text = std::array<char, 32>;

        template <typename... Values>
        Text Written(std::format_string<Values...> pattern, Values&&... values)
        {
            Text text{};
            std::format_to_n(text.data(), text.size() - 1, pattern, std::forward<Values>(values)...);
            return text;
        }

        void Box(f32 width, const char* value)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const ImVec2 to{from.x + width, from.y + ImGui::GetFrameHeight()};
            const ImVec2 padding = ImGui::GetStyle().FramePadding;
            ImDrawList& list = *ImGui::GetWindowDrawList();
            list.AddRectFilled(from, to, ImGui::GetColorU32(ImGuiCol_FrameBg), ImGui::GetStyle().FrameRounding);
            list.PushClipRect(from, to, true);
            list.AddText({from.x + padding.x * 0.5F, from.y + padding.y}, ImGui::GetColorU32(ImGuiCol_Text), value);
            list.PopClipRect();
            ImGui::Dummy({width, to.y - from.y});
        }

        void Tag(const char* letter, ImU32 colour)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const f32 height = ImGui::GetFrameHeight();
            const f32 width = height * 0.75F;
            ImDrawList& list = *ImGui::GetWindowDrawList();
            list.AddRectFilled(from, {from.x + width, from.y + height}, colour, ImGui::GetStyle().FrameRounding);
            list.AddText(
                {from.x + (width - ImGui::CalcTextSize(letter).x) * 0.5F, from.y + ImGui::GetStyle().FramePadding.y},
                IM_COL32_WHITE, letter);
            ImGui::Dummy({width, height});
            ImGui::SameLine(0.0F, 0.0F);
        }

        void Label(const char* name)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(name);
            ImGui::TableNextColumn();
        }

        void Vector(const char* name, const Vec3& value)
        {
            Label(name);
            const f32 gap = 2.0F;
            const f32 part = (ImGui::GetContentRegionAvail().x - gap * 2.0F) / 3.0F;
            const f32 box = part - ImGui::GetFrameHeight() * 0.75F;
            Tag("X", IM_COL32(178, 56, 52, 255));
            Box(box, Written("{:.2f}", value.x).data());
            ImGui::SameLine(0.0F, gap);
            Tag("Y", IM_COL32(84, 138, 50, 255));
            Box(box, Written("{:.2f}", value.y).data());
            ImGui::SameLine(0.0F, gap);
            Tag("Z", IM_COL32(48, 98, 176, 255));
            Box(box, Written("{:.2f}", value.z).data());
        }

        void Value(const char* name, const char* value)
        {
            Label(name);
            Box(ImGui::GetContentRegionAvail().x, value);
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

    void ShowProperties(world::World& world, world::EntityId entity)
    {
        if (!world.IsAlive(entity))
        {
            ImGui::TextDisabled("Click an entity to see it here.");
            return;
        }

        const std::string name = application::NameOf(world, entity);
        ImGui::TextUnformatted(name.c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("#%u", entity.Index);
        ImGui::Spacing();

        if (const Transform* transform = world.Find<Transform>(entity); transform && BeginSection("Transform"))
        {
            Vector("Position", transform->Position);
            Vector("Rotation", glm::degrees(glm::eulerAngles(transform->Rotation)));
            Vector("Scale", transform->Scale);
            ImGui::EndTable();
        }

        if (const world::Shape* shape = world.Find<world::Shape>(entity); shape && BeginSection("Shape"))
        {
            const Color tint = shape->Tint;
            Value("Model", Written("{}", shape->Model.Index).data());
            Value("Tint", Written("{}, {}, {}, {}", tint.R, tint.G, tint.B, tint.A).data());
            Value("Hidden", shape->IsHidden ? "yes" : "no");
            ImGui::EndTable();
        }
    }

}  // namespace bfrost::imgui
