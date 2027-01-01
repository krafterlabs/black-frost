#include "outline.h"

#include "textSearch.h"

#include <algorithm>
#include <format>
#include <map>

namespace bfrost::editor
{
    namespace
    {
        std::string_view GroupOf(std::string_view name)
        {
            const usize end = name.find_last_not_of("0123456789");
            const bool isNumbered = end != std::string_view::npos && end + 1 < name.size() && name[end] == ' ';
            return isNumbered ? name.substr(0, end) : std::string_view{};
        }

        using Children = std::map<u32, std::vector<OutlineEntry>>;

        void Append(std::vector<OutlineEntry>& entries, Children& children, OutlineEntry entry)
        {
            const u32 index = entry.Entity.Index;
            const u32 depth = entry.Depth + 1;
            entries.push_back(std::move(entry));
            const auto below = children.find(index);
            if (below == children.end())
            {
                return;
            }

            for (OutlineEntry& child : below->second)
            {
                child.Depth = depth;
                Append(entries, children, std::move(child));
            }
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
        Children children;
        world.EachAlive(
            [&](world::EntityId entity)
            {
                std::string name = NameOf(world, entity);
                if (!Holds(name, search))
                {
                    return;
                }

                if (const world::Parent* parent = world.Find<world::Parent>(entity);
                    search.empty() && parent != nullptr && world.IsAlive(parent->Of))
                {
                    children[parent->Of.Index].push_back({entity, std::move(name)});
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
                rows.push_back({.Group = {}, .Entries = {}});
                Append(rows.back().Entries, children, std::move(entry));
                continue;
            }

            const auto [at, isNew] = groups.try_emplace(group, rows.size());
            if (isNew)
            {
                rows.push_back({.Group = group, .Entries = {}});
            }

            Append(rows[at->second].Entries, children, std::move(entry));
        }

        return rows;
    }

}  // namespace bfrost::editor
