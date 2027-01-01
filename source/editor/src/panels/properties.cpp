#include "properties.h"

#include "entityEdit.h"
#include "entityKind.h"
#include "imgui/icons.h"
#include "names.h"
#include "outline.h"

#include <imgui_internal.h>

#include <array>
#include <cmath>
#include <format>
#include <string>

namespace bfrost::editor
{
    namespace
    {
        using Text = std::array<char, 32>;

        constexpr f32 FIELD = 22.0F;
        constexpr f32 VALUE_AT = 79.0F;

        template <typename... Values>
        Text Written(std::format_string<Values...> pattern, Values&&... values)
        {
            Text text{};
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

        bool Vector(const Look& look, const char* name, Vec3& value, f32 speed)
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
            bool isChanged = Number(look, at(0.0F), "##X", 0xB5403C, value.x, speed);
            isChanged = Number(look, at(1.0F), "##Y", 0x48792A, value.y, speed) || isChanged;
            isChanged = Number(look, at(2.0F), "##Z", 0x2F66AD, value.z, speed) || isChanged;
            ImGui::PopID();
            ImGui::SetCursorScreenPos(next);
            ImGui::Dummy({0.0F, 0.0F});
            return isChanged;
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

        void Visible(const Look& look, ImVec2 at, world::Shape& shape)
        {
            ImDrawList& list = *ImGui::GetWindowDrawList();
            const Box box{at, {at.x + 16.0F * look.Scale, at.y + 16.0F * look.Scale}};
            ImGui::SetCursorScreenPos(at);
            if (ImGui::InvisibleButton("visible", {62.0F * look.Scale, 16.0F * look.Scale}))
            {
                shape.IsHidden = !shape.IsHidden;
            }

            Tooltip("Show or hide; not saved");
            if (!shape.IsHidden)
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
        }

        void Tint(const Look& look, const Box& box, world::Shape& shape)
        {
            if (shape.Model.Index != 0)
            {
                Value(look, box, "Set by the mesh file");
                return;
            }

            const Color colour = shape.Tint;
            std::array<f32, 3> parts{static_cast<f32>(colour.R) / 255.0F, static_cast<f32>(colour.G) / 255.0F,
                                     static_cast<f32>(colour.B) / 255.0F};
            ImGui::SetCursorScreenPos(box.From);
            if (ImGui::ColorEdit3("##tint", parts.data(), ImGuiColorEditFlags_NoInputs))
            {
                const auto byte = [](f32 part)
                {
                    return static_cast<u8>(std::lround(Sane(part, 0.0F) * 255.0F));
                };

                shape.Tint = {.R = byte(parts[0]), .G = byte(parts[1]), .B = byte(parts[2]), .A = colour.A};
            }
        }

        void Model(const Look& look, world::Shape& shape, const application::ModelLibrary* models)
        {
            const Box mesh = Label(look, "Mesh");
            const std::string name =
                MeshName(models != nullptr ? models->NameOf(shape.Model) : std::string_view{}, shape.Model);
            Value(look, mesh, name.c_str(), icon::CUBE, look.Colours.Model);

            const Box tint = Label(look, "Tint");
            const ImVec2 next = ImGui::GetCursorScreenPos();
            Tint(look, tint, shape);
            ImGui::SetCursorScreenPos(next);
            ImGui::Dummy({0.0F, 0.0F});
        }

        void AddComponent(const Look& look, world::World& world, world::EntityId entity)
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
                    world.Add<Transform>(entity, {});
                }

                if (ImGui::MenuItem("Model", nullptr, false, !hasShape))
                {
                    world.Add<world::Shape>(entity, {});
                }

                ImGui::EndPopup();
            }
        }
    }  // namespace

    void Properties::Show(const Look& look, world::World& world, world::EntityId entity,
                          const application::ModelLibrary* models)
    {
        if (!world.IsAlive(entity))
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            Write(look, *ImGui::GetWindowDrawList(), {from.x + 12.0F * look.Scale, from.y + 12.0F * look.Scale},
                  look.Colours.Dim, "Click an entity to see it here.");
            return;
        }

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0.0F, 0.0F});
        ImGui::PushID(static_cast<int>(entity.Index));
        ShowHead(look, world, entity);
        if (Transform* transform = world.Find<Transform>(entity);
            transform && Section(look, "Transform", icon::AXES, look.Colours.Water))
        {
            ShowTransform(look, *transform);
        }

        if (world::Shape* shape = world.Find<world::Shape>(entity);
            shape && Section(look, "Model", icon::CUBE, look.Colours.Model))
        {
            Model(look, *shape, models);
        }

        AddComponent(look, world, entity);
        ImGui::PopID();
        ImGui::PopStyleVar();
    }

    void Properties::ShowHead(const Look& look, world::World& world, world::EntityId entity)
    {
        const ImVec2 from = ImGui::GetCursorScreenPos();
        const f32 width = ImGui::GetContentRegionAvail().x;
        const EntityKind kind = KindOf(look, world, entity);
        ImDrawList& list = *ImGui::GetWindowDrawList();
        Write(look, list, {from.x + 9.0F * look.Scale, from.y + 9.0F * look.Scale}, kind.Colour, kind.Icon, 18.0F);
        world::Shape* shape = world.Find<world::Shape>(entity);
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
            world.Add<world::Name>(entity, {Typed.data()});
        }

        const Text index = Written("#{}", entity.Index);
        Write(look, list, {box.To.x + 7.0F * look.Scale, from.y + 11.0F * look.Scale}, look.Colours.Dim, index.data(),
              look.Small);
        if (shape != nullptr)
        {
            Visible(look, {from.x + width - 64.0F * look.Scale, from.y + 10.0F * look.Scale}, *shape);
        }

        ImGui::SetCursorScreenPos(from);
        ImGui::Dummy({width, 36.0F * look.Scale});
    }

    void Properties::ShowTransform(const Look& look, Transform& transform)
    {
        Vector(look, "Position", transform.Position, 0.1F);
        if (transform.Rotation != Turned)
        {
            Turned = transform.Rotation;
            Degrees = glm::degrees(glm::eulerAngles(Turned)) + Vec3{0.0F};
        }

        if (Vector(look, "Rotation", Degrees, 0.5F))
        {
            Turned = Quat(glm::radians(Degrees));
            transform.Rotation = Turned;
        }

        Vector(look, "Scale", transform.Scale, 0.01F);
    }

}  // namespace bfrost::editor
