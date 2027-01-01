#include "properties.h"

#include "entityEdit.h"
#include "entityKind.h"
#include "imgui/icons.h"
#include "names.h"
#include "outline.h"

#include <imgui_internal.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <string>

namespace bfrost::editor
{
    namespace
    {
        using Short = std::array<char, 32>;

        constexpr f32 FIELD = 22.0F;
        constexpr f32 VALUE_AT = 79.0F;

        template <typename... Values>
        Short Written(std::format_string<Values...> pattern, Values&&... values)
        {
            Short text{};
            std::format_to_n(text.data(), text.size() - 1, pattern, std::forward<Values>(values)...);
            return text;
        }

        void Field(const Look& look, const Box& box)
        {
            ImDrawList& list = *ImGui::GetWindowDrawList();
            Fill(list, box, look.Colours.Field, 4.0F * look.Scale);
            Edge(list, box, look.Colours.Edge, 4.0F * look.Scale);
        }

        Box Label(const Look& look, const char* name)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const f32 width = ImGui::GetContentRegionAvail().x;
            Write(look, *ImGui::GetWindowDrawList(),
                  {from.x + (look.Sizes.Padding + 3.0F) * look.Scale,
                   Centred(look, from.y, look.Sizes.PropertyRowHeight, look.Small)},
                  look.Colours.Soft, name, look.Small);
            ImGui::Dummy({width, look.Sizes.PropertyRowHeight * look.Scale});
            const f32 top = Centred(look, from.y, look.Sizes.PropertyRowHeight, FIELD);
            return {{from.x + VALUE_AT * look.Scale, top},
                    {from.x + width - look.Sizes.Padding * look.Scale, top + FIELD * look.Scale}};
        }

        bool Number(const Look& look, const Box& box, const char* axis, u32 colour, f32& value, f32 speed)
        {
            ImDrawList& list = *ImGui::GetWindowDrawList();
            const f32 tag = 17.0F * look.Scale;
            list.AddRectFilled(box.From, {box.From.x + tag, box.To.y}, Paint(colour), 4.0F * look.Scale,
                               ImDrawFlags_RoundLeft);
            Write(look, list,
                  {box.From.x + (tag - TextWidth(look, axis + 2, look.Tag)) * 0.5F, box.From.y + 5.0F * look.Scale},
                  0xFFFFFF, axis + 2, look.Tag);
            const f32 usual = value;
            ImGui::SetCursorScreenPos({box.From.x + tag, box.From.y});
            ImGui::SetNextItemWidth(box.To.x - box.From.x - tag);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                                {4.0F * look.Scale, (box.To.y - box.From.y - ImGui::GetFontSize()) * 0.5F});
            const bool isChanged =
                ImGui::DragFloat(axis, &value, speed, -VALUE_LIMIT, VALUE_LIMIT, "%.2f", ImGuiSliderFlags_AlwaysClamp);
            ImGui::PopStyleVar();
            value = Sane(value, usual);
            return isChanged;
        }

        u32 Vector(const Look& look, const char* name, Vec3& value, f32 speed)
        {
            const Box room = Label(look, name);
            const ImVec2 next = ImGui::GetCursorScreenPos();
            const f32 gap = 4.0F * look.Scale;
            const f32 part = (room.To.x - room.From.x - gap * 2.0F) / 3.0F;
            const auto at = [&](f32 index)
            {
                const f32 left = room.From.x + index * (part + gap);
                return Box{{left, room.From.y}, {left + part, room.To.y}};
            };

            ImGui::PushID(name);
            u32 changed = 0;
            const auto axis = [&](f32 index, const char* id, u32 colour, f32& part)
            {
                if (Number(look, at(index), id, colour, part, speed))
                {
                    changed = ImGui::GetItemID();
                }
            };

            axis(0.0F, "##X", 0xB5403C, value.x);
            axis(1.0F, "##Y", 0x48792A, value.y);
            axis(2.0F, "##Z", 0x2F66AD, value.z);
            ImGui::PopID();
            ImGui::SetCursorScreenPos(next);
            ImGui::Dummy({0.0F, 0.0F});
            return changed;
        }

        void Value(const Look& look, const Box& box, const char* value, const char* glyph = "", u32 colour = 0)
        {
            Field(look, box);
            ImDrawList& list = *ImGui::GetWindowDrawList();
            f32 left = box.From.x + 8.0F * look.Scale;
            if (*glyph != '\0')
            {
                Write(look, list, {left, box.From.y + 4.5F * look.Scale}, colour, glyph);
                left += 20.0F * look.Scale;
            }

            list.PushClipRect(box.From, box.To, true);
            Write(look, list, {left, box.From.y + 4.5F * look.Scale}, look.Colours.Text, value);
            list.PopClipRect();
        }

        bool Section(const Look& look, const char* title, const char* glyph, u32 colour)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const f32 width = ImGui::GetContentRegionAvail().x;
            const Box box{from, {from.x + width, from.y + look.Sizes.PropertyRowHeight * look.Scale}};
            ImGuiStorage& storage = *ImGui::GetStateStorage();
            const ImGuiID id = ImGui::GetID(title);
            bool isOpen = storage.GetBool(id, true);
            if (ImGui::InvisibleButton(title, {width, look.Sizes.PropertyRowHeight * look.Scale}))
            {
                isOpen = !isOpen;
                storage.SetBool(id, isOpen);
            }

            ImDrawList& list = *ImGui::GetWindowDrawList();
            Fill(list, box, look.Colours.Header);
            list.AddLine(from, {box.To.x, from.y}, Paint(look.Colours.Edge), look.Scale);
            Fill(list, {from, {from.x + 3.0F * look.Scale, box.To.y}}, colour);
            const f32 top = Centred(look, from.y, look.Sizes.PropertyRowHeight, look.Text);
            Write(look, list, {from.x + 9.0F * look.Scale, top + look.Scale}, look.Colours.Soft,
                  isOpen ? icon::DOWN : icon::RIGHT, look.Tag);
            Write(look, list, {from.x + 27.0F * look.Scale, top}, colour, glyph);
            Write(look, list, {from.x + 47.0F * look.Scale, top}, look.Colours.Text, title);
            Write(look, list, {box.To.x - 22.0F * look.Scale, top}, look.Colours.Off, icon::MORE);
            return isOpen;
        }

        bool Visible(const Look& look, ImVec2 at, bool isVisible)
        {
            ImDrawList& list = *ImGui::GetWindowDrawList();
            const Box box{at, {at.x + 16.0F * look.Scale, at.y + 16.0F * look.Scale}};
            ImGui::SetCursorScreenPos(at);
            const bool isPressed = ImGui::InvisibleButton("visible", {62.0F * look.Scale, 16.0F * look.Scale});
            Tooltip("Show or hide; not saved");
            if (isVisible)
            {
                list.AddRectFilled(box.From, box.To, Paint(look.Colours.Accent), 4.0F * look.Scale);
                Write(look, list, {at.x + 3.0F * look.Scale, at.y + 2.5F * look.Scale}, look.Colours.OnAccent,
                      icon::CHECK, look.Tag);
            }
            else
            {
                Field(look, box);
            }

            Write(look, list, {box.To.x + 6.0F * look.Scale, at.y + 2.0F * look.Scale}, look.Colours.Dim, "Visible",
                  look.Small);
            return isPressed;
        }

        bool Tint(const Box& box, Color& colour)
        {
            std::array<f32, 4> parts{static_cast<f32>(colour.R) / 255.0F, static_cast<f32>(colour.G) / 255.0F,
                                     static_cast<f32>(colour.B) / 255.0F, static_cast<f32>(colour.A) / 255.0F};
            ImGui::SetCursorScreenPos(box.From);
            if (!ImGui::ColorEdit4("##tint", parts.data(), ImGuiColorEditFlags_NoInputs))
            {
                return false;
            }

            const auto byte = [](f32 part)
            {
                return static_cast<u8>(std::lround(std::clamp(Sane(part, 0.0F), 0.0F, 1.0F) * 255.0F));
            };

            colour = {.R = byte(parts[0]), .G = byte(parts[1]), .B = byte(parts[2]), .A = byte(parts[3])};
            return true;
        }

        void AddComponent(const Look& look, world::World& world, world::EntityId entity,
                          application::Commands& commands)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const f32 width = ImGui::GetContentRegionAvail().x;
            const bool hasTransform = world.Find<Transform>(entity) != nullptr;
            const bool hasShape = world.Find<world::Shape>(entity) != nullptr;
            ImGui::SetCursorScreenPos({from.x + 40.0F * look.Scale, from.y + 8.0F * look.Scale});
            ImGui::BeginDisabled(hasTransform && hasShape);
            if (ImGui::Button("+  Add component", {width - 80.0F * look.Scale, 26.0F * look.Scale}))
            {
                ImGui::OpenPopup("components");
            }

            ImGui::EndDisabled();
            if (ImGui::BeginPopup("components"))
            {
                if (ImGui::MenuItem("Transform", nullptr, false, !hasTransform))
                {
                    commands.Post({.Entity = entity, .Value = Transform{}, .IsAdding = true});
                }

                if (ImGui::MenuItem("Model", nullptr, false, !hasShape))
                {
                    commands.Post({.Entity = entity, .Value = world::Shape{}, .IsAdding = true});
                }

                ImGui::EndPopup();
            }
        }
    }  // namespace

    void Properties::Show(const Look& look, world::World& world, world::EntityId entity,
                          const application::ModelLibrary* models, application::Commands& commands)
    {
        if (!world.IsAlive(entity))
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            Write(look, *ImGui::GetWindowDrawList(), {from.x + 12.0F * look.Scale, from.y + 12.0F * look.Scale},
                  look.Colours.Dim, "Click an entity to see it here.");
            return;
        }

        if (!ImGui::IsAnyItemActive())
        {
            Dragged = 0;
        }

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0.0F, 0.0F});
        ImGui::PushID(static_cast<int>(entity.Index));
        ShowHead(look, world, entity, commands);
        if (const Transform* transform = world.Find<Transform>(entity);
            transform && Section(look, "Transform", icon::AXES, look.Colours.Water))
        {
            ShowTransform(look, *transform, entity, commands);
        }

        if (const world::Shape* shape = world.Find<world::Shape>(entity);
            shape && Section(look, "Model", icon::CUBE, look.Colours.Model))
        {
            ShowModel(look, *shape, entity, models, commands);
        }

        AddComponent(look, world, entity, commands);
        ImGui::PopID();
        ImGui::PopStyleVar();
    }

    void Properties::ShowHead(const Look& look, world::World& world, world::EntityId entity,
                              application::Commands& commands)
    {
        const ImVec2 from = ImGui::GetCursorScreenPos();
        const f32 width = ImGui::GetContentRegionAvail().x;
        const EntityKind kind = KindOf(look, world, entity);
        ImDrawList& list = *ImGui::GetWindowDrawList();
        Write(look, list, {from.x + 9.0F * look.Scale, from.y + 9.0F * look.Scale}, kind.Colour, kind.Icon, 18.0F);
        const world::Shape* shape = world.Find<world::Shape>(entity);
        const f32 tail = (shape != nullptr ? 100.0F : 36.0F) * look.Scale;
        const Box box{{from.x + 33.0F * look.Scale, from.y + 7.0F * look.Scale},
                      {from.x + width - tail, from.y + 29.0F * look.Scale}};

        if (ImGui::GetActiveID() != ImGui::GetID("##name"))
        {
            Typed = {};
            const world::Name* name = world.Find<world::Name>(entity);
            if (name != nullptr)
            {
                name->Text.copy(Typed.data(), Typed.size() - 1);
            }
        }

        ImGui::SetCursorScreenPos(box.From);
        ImGui::SetNextItemWidth(box.To.x - box.From.x);
        if (ImGui::InputTextWithHint("##name", NameOf(world, entity).c_str(), Typed.data(), Typed.size()))
        {
            commands.Post({entity, world::Name{Typed.data()}, IsContinuing(ImGui::GetItemID())});
        }

        const Short index = Written("#{}", entity.Index);
        Write(look, list, {box.To.x + 7.0F * look.Scale, from.y + 11.0F * look.Scale}, look.Colours.Dim, index.data(),
              look.Small);
        if (shape != nullptr &&
            Visible(look, {from.x + width - 64.0F * look.Scale, from.y + 10.0F * look.Scale}, !shape->IsHidden))
        {
            world::Shape edited = *shape;
            edited.IsHidden = !edited.IsHidden;
            commands.Post({entity, edited});
        }

        ImGui::SetCursorScreenPos(from);
        ImGui::Dummy({width, 36.0F * look.Scale});
    }

    void Properties::ShowTransform(const Look& look, const Transform& transform, world::EntityId entity,
                                   application::Commands& commands)
    {
        Transform edited = transform;
        if (const u32 field = Vector(look, "Position", edited.Position, 0.1F); field != 0)
        {
            commands.Post({entity, edited, IsContinuing(field)});
        }

        if (transform.Rotation != Turned)
        {
            Turned = transform.Rotation;
            Degrees = glm::degrees(glm::eulerAngles(Turned)) + Vec3{0.0F};
        }

        if (const u32 field = Vector(look, "Rotation", Degrees, 0.5F); field != 0)
        {
            Turned = Quat(glm::radians(Degrees));
            edited.Rotation = Turned;
            commands.Post({entity, edited, IsContinuing(field)});
        }

        if (const u32 field = Vector(look, "Scale", edited.Scale, 0.01F); field != 0)
        {
            commands.Post({entity, edited, IsContinuing(field)});
        }
    }

    void Properties::ShowModel(const Look& look, const world::Shape& shape, world::EntityId entity,
                               const application::ModelLibrary* models, application::Commands& commands)
    {
        const Box mesh = Label(look, "Mesh");
        const std::string name =
            MeshName(models != nullptr ? models->NameOf(shape.Model) : std::string_view{}, shape.Model);
        Value(look, mesh, name.c_str(), icon::CUBE, look.Colours.Model);

        const Box tint = Label(look, "Tint");
        const ImVec2 next = ImGui::GetCursorScreenPos();
        if (shape.Model.Index != 0)
        {
            Value(look, tint, "Set by the mesh file");
        }
        else if (world::Shape edited = shape; Tint(tint, edited.Tint))
        {
            commands.Post({entity, edited, IsContinuing(ImGui::GetID("##tint"))});
        }

        ImGui::SetCursorScreenPos(next);
        ImGui::Dummy({0.0F, 0.0F});
    }

    bool Properties::IsContinuing(u32 field)
    {
        const bool isSame = Dragged == field;
        Dragged = field;
        return isSame;
    }

}  // namespace bfrost::editor
