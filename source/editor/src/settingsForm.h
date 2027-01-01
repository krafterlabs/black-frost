#pragma once

#include <base/types.h>

#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace bfrost::editor
{

    enum class FieldKind : u8
    {
        Toggle,
        Whole,
        Number,
        Choice,
        Text
    };

    struct Field
    {
    public:
        std::string_view Section;
        std::string_view Key;
        const char* Label;
        FieldKind Kind;
        std::string_view Usual;
        f32 Lowest = 0.0F;
        f32 Highest = 1.0F;
        std::span<const char* const> Choices{};
    };

    enum class FormKind : u8
    {
        Engine,
        Editor
    };

    struct Form
    {
    public:
        FormKind Kind = FormKind::Engine;
        std::span<const Field> Fields{};
        std::vector<std::string> Base{};
        std::vector<std::string> Values{};
        std::vector<std::string> Saved{};
    };

    std::span<const Field> FieldsOf(FormKind kind);
    const char* OwnFileOf(FormKind kind);
    Form LoadForm(const std::filesystem::path& folder, FormKind kind);
    bool SaveForm(const std::filesystem::path& folder, Form& form);

}  // namespace bfrost::editor
