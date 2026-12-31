#include <application/outline.h>

#include <algorithm>
#include <cctype>
#include <format>
#include <map>

namespace bfrost::application
{
    namespace
    {
        std::string_view GroupOf(std::string_view name)
        {
            const usize end = name.find_last_not_of("0123456789");
            const bool isNumbered = end != std::string_view::npos && end + 1 < name.size() && name[end] == ' ';
            return isNumbered ? name.substr(0, end) : std::string_view{};
        }

        bool Holds(std::string_view name, std::string_view search)
        {
            const auto isSame = [](char first, char second)
            {
                return std::tolower(static_cast<unsigned char>(first)) ==
                       std::tolower(static_cast<unsigned char>(second));
            };

            return search.empty() || !std::ranges::search(name, search, isSame).empty();
        }
    }  // namespace

    std::string NameOf(world::World& world, world::EntityId entity)
    {
        const world::Name* name = world.Find<world::Name>(entity);
        return name != nullptr && !name->Text.empty() ? name->Text : std::format("Entity {}", entity.Index);
    }

    std::vector<OutlineRow> OutlineOf(world::World& world, std::string_view search)
    {
        std::vector<OutlineEntry> found;
        std::map<std::string, usize, std::less<>> sizes;
        world.EachAlive(
            [&](world::EntityId entity)
            {
                std::string name = NameOf(world, entity);
                if (!Holds(name, search))
                {
                    return;
                }

                ++sizes[std::string(GroupOf(name))];
                found.push_back({entity, std::move(name)});
            });

        std::vector<OutlineRow> rows;
        std::map<std::string, usize, std::less<>> groups;
        for (OutlineEntry& entry : found)
        {
            const std::string group{GroupOf(entry.Name)};
            if (group.empty() || sizes[group] < OUTLINE_GROUP_SIZE)
            {
                rows.push_back({.Group = {}, .Entries = {std::move(entry)}});
                continue;
            }

            const auto [at, isNew] = groups.try_emplace(group, rows.size());
            if (isNew)
            {
                rows.push_back({.Group = group, .Entries = {}});
            }

            rows[at->second].Entries.push_back(std::move(entry));
        }

        return rows;
    }

}  // namespace bfrost::application
