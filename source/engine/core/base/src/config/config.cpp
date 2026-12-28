#include <base/config/config.h>
#include <base/diagnostics/logMacros.h>

#include <ini.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <system_error>

namespace bfrost {
    namespace {

        bool IsPlain(std::string_view text, std::string_view forbidden) {
            const bool isTrimmed = text.empty() || (text.front() != ' ' && text.front() != '\t' && text.back() != ' ' &&
                                                    text.back() != '\t');
            return isTrimmed && text.find_first_of(forbidden) == std::string_view::npos;
        }

        int ReadEntry(void* user, const char* section, const char* key, const char* value) {
            return static_cast<Config*>(user)->Set(section, key, value) ? 1 : 0;
        }

    }  // namespace

    bool Config::Load(std::string_view path) {
        return ini_parse(std::string(path).c_str(), ReadEntry, this) == 0;
    }

    bool Config::Set(std::string_view section, std::string_view key, std::string_view value) {
        const bool isValid = !section.empty() && !key.empty() && IsPlain(section, "[]\r\n;") &&
                             IsPlain(key, "=:[]\r\n;#") && IsPlain(value, "\r\n") &&
                             value.find(" ;") == std::string_view::npos;
        if (!isValid) {
            return false;
        }

        const auto found = std::ranges::find_if(
            Entries, [&](const Entry& entry) { return entry.Section == section && entry.Key == key; });
        if (found != Entries.end()) {
            found->Value = value;
            return true;
        }
        Entries.push_back({std::string(section), std::string(key), std::string(value)});
        return true;
    }

    std::optional<std::string_view> Config::Find(std::string_view section, std::string_view key) const {
        const auto found = std::ranges::find_if(
            Entries, [&](const Entry& entry) { return entry.Section == section && entry.Key == key; });
        if (found == Entries.end()) {
            return std::nullopt;
        }
        return found->Value;
    }

    u32 Config::ReadU32(std::string_view section, std::string_view key, u32 fallback) const {
        const std::optional<std::string_view> text = Find(section, key);
        if (!text) {
            return fallback;
        }
        u32 value = 0;
        const char* end = std::to_address(text->end());
        const std::from_chars_result result = std::from_chars(std::to_address(text->begin()), end, value);
        if (result.ec != std::errc{} || result.ptr != end) {
            BFROST_LOG_WARN(Base, "setting is not a whole number section={} key={} value={}", section, key, *text);
            return fallback;
        }
        return value;
    }

    f32 Config::ReadF32(std::string_view section, std::string_view key, f32 fallback) const {
        const std::optional<std::string_view> text = Find(section, key);
        if (!text) {
            return fallback;
        }
        const std::string terminated(*text);
        char* end = nullptr;
        const f32 value = std::strtof(terminated.c_str(), &end);
        if (terminated.empty() || *end != '\0' || !std::isfinite(value)) {
            BFROST_LOG_WARN(Base, "setting is not a number section={} key={} value={}", section, key, *text);
            return fallback;
        }
        return value;
    }

    bool Config::ReadBool(std::string_view section, std::string_view key, bool fallback) const {
        const std::optional<std::string_view> text = Find(section, key);
        if (!text) {
            return fallback;
        }
        if (*text != "true" && *text != "false") {
            BFROST_LOG_WARN(Base, "setting is not true or false section={} key={} value={}", section, key, *text);
            return fallback;
        }
        return *text == "true";
    }

    bool Config::Save(std::string_view path) const {
        std::vector<Entry> sorted = Entries;
        std::ranges::stable_sort(sorted, {}, &Entry::Section);

        const std::filesystem::path file(path);
        std::filesystem::path temporary = file;
        temporary += ".tmp";
        std::error_code error;
        std::filesystem::create_directories(file.parent_path(), error);
        {
            std::ofstream out(temporary, std::ios::trunc);
            std::string_view section;
            for (const Entry& entry : sorted) {
                if (entry.Section != section) {
                    section = entry.Section;
                    out << '[' << section << "]\n";
                }
                out << entry.Key << " = " << entry.Value << '\n';
            }
            if (!out.flush()) {
                return false;
            }
        }
        std::filesystem::rename(temporary, file, error);
        return !error;
    }

}  // namespace bfrost
