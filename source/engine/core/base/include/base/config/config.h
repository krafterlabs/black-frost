#pragma once

#include <base/types.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

class INIReader;

namespace bfrost
{

    class Config
    {
    public:
        Config();
        ~Config();

        Config(Config&&) = delete;

        bool Load(std::string_view path);
        bool LoadText(std::string_view text);

        std::optional<std::string> Find(std::string_view section, std::string_view key) const;

        u32 ReadU32(std::string_view section, std::string_view key, u32 fallback) const;
        f32 ReadF32(std::string_view section, std::string_view key, f32 fallback) const;
        bool ReadBool(std::string_view section, std::string_view key, bool fallback) const;
        std::vector<std::string> KeysOnlyInTheLastFile() const;

    private:
        bool Keep(std::unique_ptr<INIReader> file);
        const INIReader* FileWith(std::string_view section, std::string_view key) const;

    private:
        std::vector<std::unique_ptr<INIReader>> Files;
    };

}  // namespace bfrost
