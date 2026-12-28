#pragma once

#include <base/types.h>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace bfrost {

    class Config {
    public:
        [[nodiscard]] bool Load(std::string_view path);

        [[nodiscard]] bool Save(std::string_view path) const;

        [[nodiscard]] bool Set(std::string_view section, std::string_view key, std::string_view value);

        [[nodiscard]] std::optional<std::string_view> Find(std::string_view section, std::string_view key) const;

        [[nodiscard]] u32 ReadU32(std::string_view section, std::string_view key, u32 fallback) const;
        [[nodiscard]] f32 ReadF32(std::string_view section, std::string_view key, f32 fallback) const;
        [[nodiscard]] bool ReadBool(std::string_view section, std::string_view key, bool fallback) const;

    private:
        struct Entry {
        public:
            std::string Section;
            std::string Key;
            std::string Value;
        };

    private:
        std::vector<Entry> Entries;
    };

}  // namespace bfrost
