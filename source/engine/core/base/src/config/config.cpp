#include <base/config/config.h>

#include <cpp/INIReader.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <ranges>
#include <utility>

namespace bfrost
{
    Config::Config() = default;
    Config::~Config() = default;

    bool Config::Load(std::string_view path)
    {
        return Keep(std::make_unique<INIReader>(std::string(path)));
    }

    bool Config::LoadText(std::string_view text)
    {
        return Keep(std::make_unique<INIReader>(text.data(), text.size()));
    }

    std::optional<std::string> Config::Find(std::string_view section, std::string_view key) const
    {
        const INIReader* file = FileWith(section, key);
        if (file == nullptr)
        {
            return std::nullopt;
        }

        return file->Get(std::string(section), std::string(key), "");
    }

    u32 Config::ReadU32(std::string_view section, std::string_view key, u32 fallback) const
    {
        const INIReader* file = FileWith(section, key);
        if (file == nullptr)
        {
            return fallback;
        }

        const i64 value = file->GetInteger64(std::string(section), std::string(key), -1);
        return value < 0 || value > std::numeric_limits<u32>::max() ? fallback : static_cast<u32>(value);
    }

    f32 Config::ReadF32(std::string_view section, std::string_view key, f32 fallback) const
    {
        const INIReader* file = FileWith(section, key);
        if (file == nullptr)
        {
            return fallback;
        }

        const f32 value =
            static_cast<f32>(file->GetReal(std::string(section), std::string(key), static_cast<double>(fallback)));
        return std::isfinite(value) ? value : fallback;
    }

    bool Config::ReadBool(std::string_view section, std::string_view key, bool fallback) const
    {
        const INIReader* file = FileWith(section, key);
        return file == nullptr ? fallback : file->GetBoolean(std::string(section), std::string(key), fallback);
    }

    std::vector<std::string> Config::KeysOnlyInTheLastFile() const
    {
        std::vector<std::string> only;
        if (Files.empty())
        {
            return only;
        }

        const INIReader& last = *Files.back();
        for (const std::string& section : last.Sections())
        {
            for (const std::string& key : last.Keys(section))
            {
                if (std::ranges::none_of(Files | std::views::take(Files.size() - 1),
                                         [&](const auto& file) { return file->HasValue(section, key); }))
                {
                    only.push_back(std::format("{}.{}", section, key));
                }
            }
        }

        return only;
    }

    bool Config::Keep(std::unique_ptr<INIReader> file)
    {
        const bool isRead = file->ParseError() == 0;
        Files.push_back(std::move(file));
        return isRead;
    }

    const INIReader* Config::FileWith(std::string_view section, std::string_view key) const
    {
        for (const std::unique_ptr<INIReader>& file : std::views::reverse(Files))
        {
            if (file->HasValue(std::string(section), std::string(key)))
            {
                return file.get();
            }
        }

        return nullptr;
    }

}  // namespace bfrost
