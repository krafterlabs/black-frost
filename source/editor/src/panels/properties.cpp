#include "properties.h"

#include "entityKind.h"
#include "imgui/icons.h"
#include "outline.h"

#include <algorithm>
#include <array>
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

        struct Touch
        {
        public:
            u32 Changed = 0;
            bool IsActive = false;
        };

        template <typename Widget>
        void Over(const Look& look, const Box& box, Widget&& widget)
        {
            const ImVec2 after = ImGui::GetCursorScreenPos();
            const f32 pad = std::max((box.To.y - box.From.y - ImGui::GetFontSize()) * 0.5F, 0.0F);
            ImGui::SetCursorScreenPos(box.From);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4{});
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4{});
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4{});
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {4.0F * look.Scale, pad});
            ImGui::SetNextItemWidth(box.To.x - box.From.x);
            widget();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(3);
            ImGui::SetCursorScreenPos(after);
            ImGui::Dummy({0.0F, 0.0F});
        }

        void Number(const Look& look, const Box& box, const char* axis, u32 colour, f32& value, f32 speed,
                    Touch& touch)
        {
            Field(look, box);
            ImDrawList& list = *ImGui::GetWindowDrawList();
            const f32 tag = 17.0F * look.Scale;
            list.AddRectFilled(box.From, {box.From.x + tag, box.To.y}, Paint(colour), 4.0F * look.Scale,
                               ImDrawFlags_RoundLeft);
            Write(look, list,
                  {box.From.x + (tag - TextWidth(look, axis, look.Tag)) * 0.5F, box.From.y + 5.0F * look.Scale},
                  0xFFFFFF, axis, look.Tag);
            Over(look, {{box.From.x + tag, box.From.y}, box.To},
                 [&]
                 {
                     ImGui::PushID(axis);
                     if (ImGui::DragFloat("##value", &value, speed, 0.0F, 0.0F, "%.2f"))
                     {
                         touch.Changed = ImGui::GetItemID();
                     }

                     touch.IsActive = touch.IsActive || ImGui::IsItemActive();
                     ImGui::PopID();
                 });
        }

        Touch Vector(const Look& look, const char* name, Vec3& value, f32 speed)
        {
            const Box room = Label(look, name);
            const f32 gap = 4.0F * look.Scale;
            const f32 part = (room.To.x - room.From.x - gap * 2.0F) / 3.0F;
            const auto at = [&](f32 index)
            {
                const f32 left = room.From.x + index * (part + gap);
                return Box{{left, room.From.y}, {left + part, room.To.y}};
            };

            Touch touch;
            ImGui::PushID(name);
            Number(look, at(0.0F), "X", 0xB5403C, value.x, speed, touch);
            Number(look, at(1.0F), "Y", 0x48792A, value.y, speed, touch);
            Number(look, at(2.0F), "Z", 0x2F66AD, value.z, speed, touch);
            ImGui::PopID();
            return touch;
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
            if (isVisible)
            {
                list.AddRectFilled(box.From, box.To, Paint(look.Colours.Accent, 0.55F), 4.0F * look.Scale);
                Write(look, list, {at.x + 3.0F * look.Scale, at.y + 2.5F * look.Scale}, look.Colours.OnAccent,
                      icon::CHECK, look.Tag);
            }
            else
            {
                Field(look, box);
            }

            Write(look, list, {box.To.x + 6.0F * look.Scale, at.y + 2.0F * look.Scale}, look.Colours.Dim, "Visible",
                  look.Small);
            ImGui::SetCursorScreenPos(at);
            return ImGui::InvisibleButton("visible", {62.0F * look.Scale, 16.0F * look.Scale});
        }

        void AddComponent(const Look& look)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const f32 width = ImGui::GetContentRegionAvail().x;
            const Box box{{from.x + 40.0F * look.Scale, from.y + 8.0F * look.Scale},
                          {from.x + width - 40.0F * look.Scale, from.y + 34.0F * look.Scale}};
            ImDrawList& list = *ImGui::GetWindowDrawList();
            Fill(list, box, look.Colours.Header, 5.0F * look.Scale);
            Edge(list, box, look.Colours.Edge, 5.0F * look.Scale);
            const char* text = "+  Add component";
            Write(look, list, {(box.From.x + box.To.x - TextWidth(look, text)) * 0.5F, box.From.y + 6.0F * look.Scale},
                  look.Colours.Off, text);
            ImGui::SetCursorScreenPos(box.From);
            ImGui::InvisibleButton("add", {box.To.x - box.From.x, box.To.y - box.From.y});
            NotBuiltTip();
        }
    }  // namespace

    void Properties::Show(const Look& look, world::World& world, world::EntityId entity,
                          application::Commands& commands)
    {
        if (!world.IsAlive(entity))
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            Write(look, *ImGui::GetWindowDrawList(), {from.x + 12.0F * look.Scale, from.y + 12.0F * look.Scale},
                  look.Colours.Dim, "Click an entity to see it here.");
            return;
        }

        if (entity != Shown)
        {
            Shown = entity;
            IsTurning = false;
            IsNaming = false;
        }

        if (!ImGui::IsAnyItemActive())
        {
            Dragged = 0;
        }

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0.0F, 0.0F});
        ImGui::PushID(static_cast<int>(entity.Index));
        Head(look, world, entity, commands);
        if (const Transform* transform = world.Find<Transform>(entity);
            transform && Section(look, "Transform", icon::AXES, look.Colours.Water))
        {
            ShowTransform(look, *transform, entity, commands);
        }

        if (const world::Shape* shape = world.Find<world::Shape>(entity);
            shape && Section(look, "Model", icon::CUBE, look.Colours.Model))
        {
            ShowShape(look, *shape, entity, commands);
        }

        AddComponent(look);
        ImGui::PopID();
        ImGui::PopStyleVar();
    }

    void Properties::Head(const Look& look, world::World& world, world::EntityId entity,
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
        Field(look, box);
        if (!IsNaming)
        {
            const world::Name* name = world.Find<world::Name>(entity);
            Text = {};
            if (name != nullptr)
            {
                name->Text.copy(Text.data(), Text.size() - 1);
            }
        }

        Over(look, box,
             [&]
             {
                 ImGui::InputTextWithHint("##name", NameOf(world, entity).c_str(), Text.data(), Text.size());
                 IsNaming = ImGui::IsItemActive();
                 if (ImGui::IsItemDeactivatedAfterEdit())
                 {
                     commands.Post({entity, world::Name{Text.data()}});
                 }
             });

        const Short index = Written("#{}", entity.Index);
        Write(look, list, {box.To.x + 7.0F * look.Scale, from.y + 11.0F * look.Scale}, look.Colours.Dim,
              index.data(), look.Small);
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
        if (!IsTurning)
        {
            Angles = glm::degrees(glm::eulerAngles(transform.Rotation));
        }

        if (const Touch touch = Vector(look, "Position", edited.Position, 0.1F); touch.Changed != 0)
        {
            commands.Post({entity, edited, IsContinuing(touch.Changed)});
        }

        const Touch turn = Vector(look, "Rotation", Angles, 0.5F);
        IsTurning = turn.IsActive;
        if (turn.Changed != 0)
        {
            edited.Rotation = Quat{glm::radians(Angles)};
            commands.Post({entity, edited, IsContinuing(turn.Changed)});
        }

        if (const Touch touch = Vector(look, "Scale", edited.Scale, 0.01F); touch.Changed != 0)
        {
            commands.Post({entity, edited, IsContinuing(touch.Changed)});
        }
    }

    void Properties::ShowShape(const Look& look, const world::Shape& shape, world::EntityId entity,
                               application::Commands& commands)
    {
        const Box mesh = Label(look, "Mesh");
        const Short model = shape.Model.Index == 0 ? Written("Box") : Written("Mesh {}", shape.Model.Index);
        Value(look, mesh, model.data(), icon::CUBE, look.Colours.Model);

        Box tint = Label(look, "Tint");
        const Color colour = shape.Tint;
        const Box swatch{tint.From, {tint.From.x + FIELD * look.Scale, tint.To.y}};
        tint.From.x += (FIELD + 4.0F) * look.Scale;
        Value(look, tint, Written("{}, {}, {}, {}", colour.R, colour.G, colour.B, colour.A).data());
        if (shape.Model.Index != 0)
        {
            ImGui::GetWindowDrawList()->AddRectFilled(
                swatch.From, swatch.To, IM_COL32(colour.R, colour.G, colour.B, colour.A), 4.0F * look.Scale);
            return;
        }

        std::array<f32, 4> parts{static_cast<f32>(colour.R) / 255.0F, static_cast<f32>(colour.G) / 255.0F,
                                 static_cast<f32>(colour.B) / 255.0F, static_cast<f32>(colour.A) / 255.0F};
        const ImVec2 after = ImGui::GetCursorScreenPos();
        ImGui::SetCursorScreenPos(swatch.From);
        const f32 pad = std::max((swatch.To.y - swatch.From.y - ImGui::GetFontSize()) * 0.5F, 0.0F);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {pad, pad});
        const bool isChanged = ImGui::ColorEdit4("##tint", parts.data(), ImGuiColorEditFlags_NoInputs);
        ImGui::PopStyleVar();
        const u32 picker = ImGui::GetID("##tint");
        ImGui::SetCursorScreenPos(after);
        ImGui::Dummy({0.0F, 0.0F});
        if (!isChanged)
        {
            return;
        }

        const auto byte = [](f32 part)
        {
            return static_cast<u8>(std::clamp(part, 0.0F, 1.0F) * 255.0F + 0.5F);
        };

        world::Shape edited = shape;
        edited.Tint = {byte(parts[0]), byte(parts[1]), byte(parts[2]), byte(parts[3])};
        commands.Post({entity, edited, IsContinuing(picker)});
    }

    bool Properties::IsContinuing(u32 field)
    {
        const bool isSame = Dragged == field;
        Dragged = field;
        return isSame;
    }

}  // namespace bfrost::editor
