#include "settingsForm.h"

#include "iniText.h"
#include "settingsFile.h"
#include "textFile.h"

#include <base/config/config.h>
#include <base/diagnostics/logMacros.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <fstream>
#include <system_error>

namespace bfrost::editor
{
    namespace
    {
        constexpr usize TEXT_VALUE_LIMIT = 255;

        std::string ValueOf(const Config& files, const Field& field)
        {
            const std::string usual(field.Usual);
            const std::string found = files.Find(field.Section, field.Key).value_or(usual);
            if (field.Kind == FieldKind::Toggle)
            {
                return files.ReadBool(field.Section, field.Key, field.Usual == "true") ? "true" : "false";
            }

            if (field.Kind == FieldKind::Choice)
            {
                const bool isKnown =
                    std::ranges::any_of(field.Choices, [&](const char* choice) { return found == choice; });
                return isKnown ? found : usual;
            }

            if (field.Kind == FieldKind::Text)
            {
                return found.substr(0, TEXT_VALUE_LIMIT);
            }

            Config fallback;
            fallback.LoadText(std::format("[usual]\nvalue = {}\n", field.Usual));
            const f32 read = files.ReadF32(field.Section, field.Key, fallback.ReadF32("usual", "value", 0.0F));
            const f32 inside = std::clamp(read, field.Lowest, field.Highest);
            return field.Kind == FieldKind::Whole ? std::format("{}", std::lround(inside)) : std::format("{}", inside);
        }

        void LoadExisting(Config& files, const std::filesystem::path& file)
        {
            std::error_code unreadable;
            if (std::filesystem::exists(file, unreadable) && !files.Load(file.string()))
            {
                BFROST_LOG_WARN(Engine, "settings have a bad line file={}", file.filename().string());
            }
        }

        std::vector<std::string> ValuesOf(const Config& files, std::span<const Field> fields)
        {
            std::vector<std::string> values;
            values.reserve(fields.size());
            for (const Field& field : fields)
            {
                values.push_back(ValueOf(files, field));
            }

            return values;
        }

        bool ReadOwn(const std::filesystem::path& file, std::string& text)
        {
            std::error_code failed;
            if (!std::filesystem::exists(file, failed))
            {
                return !failed;
            }

            const bool isSmall = std::filesystem::is_regular_file(file, failed) &&
                                 std::filesystem::file_size(file, failed) <= TEXT_LIMIT && !failed;
            std::ifstream in(file, std::ios::binary);
            if (!isSmall || !in)
            {
                return false;
            }

            text.assign(std::istreambuf_iterator<char>(in), {});
            return true;
        }
    }  // namespace

    const char* OwnFileOf(FormKind kind)
    {
        return kind == FormKind::Engine ? "user.ini" : "editorChosen.ini";
    }

    Form LoadForm(const std::filesystem::path& folder, FormKind kind)
    {
        Config files;
        if (kind == FormKind::Engine)
        {
            LoadExisting(files, folder / "engine.ini");
        }
        else
        {
            LoadExisting(files, folder / "editor.ini");
            LoadExisting(files, folder / "editorUser.ini");
        }

        Form form{.Kind = kind, .Fields = FieldsOf(kind)};
        form.Base = ValuesOf(files, form.Fields);
        LoadExisting(files, folder / OwnFileOf(kind));
        form.Values = ValuesOf(files, form.Fields);
        form.Saved = form.Values;
        return form;
    }

    bool SaveForm(const std::filesystem::path& folder, Form& form)
    {
        std::string text;
        if (!ReadOwn(folder / OwnFileOf(form.Kind), text))
        {
            BFROST_LOG_WARN(Engine, "settings not saved: your file cannot be read file={}", OwnFileOf(form.Kind));
            return false;
        }

        std::vector<IniValue> values;
        for (usize at = 0; at < form.Fields.size(); ++at)
        {
            std::string& value = form.Values[at];
            std::erase_if(value, [](char letter) { return letter == '\n' || letter == '\r'; });
            values.push_back({form.Fields[at].Section, form.Fields[at].Key,
                              value == form.Base[at] ? std::nullopt : std::optional(value)});
        }

        if (!WriteSettingsFile(folder, OwnFileOf(form.Kind), RewriteIni(text, values)))
        {
            return false;
        }

        form.Saved = form.Values;
        BFROST_LOG_INFO(Engine, "settings saved file={}", OwnFileOf(form.Kind));
        return true;
    }

}  // namespace bfrost::editor
