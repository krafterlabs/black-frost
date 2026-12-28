#pragma once

#include <math/types/transform.h>

#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace bfrost::scene {

    struct EntityId {
    public:
        u32 Index = 0;
    };

    struct Shape {
    public:
        Color Tint;
    };

    class World {
    public:
        [[nodiscard]] EntityId Create();

        template <typename T>
        T& Add(EntityId entity, T component) [[clang::lifetimebound]] {
            std::vector<std::optional<T>>& items = Items<T>();
            if (items.size() <= entity.Index) {
                items.resize(entity.Index + 1);
            }
            return items[entity.Index].emplace(std::move(component));
        }

        template <typename T>
        [[nodiscard]] T* Find(EntityId entity) [[clang::lifetimebound]] {
            std::vector<std::optional<T>>& items = Items<T>();
            if (entity.Index >= items.size()) {
                return nullptr;
            }
            std::optional<T>& item = items[entity.Index];
            return item ? &*item : nullptr;
        }

        template <typename First, typename Second, typename Visit>
        void Each(Visit&& visit) {
            for (u32 index = 0; index < EntityCount; ++index) {
                VisitBoth({index}, Find<First>({index}), Find<Second>({index}), visit);
            }
        }

    private:
        struct Pool {
        public:
            virtual ~Pool() = default;
        };

        template <typename T>
        struct TypedPool : public Pool {
        public:
            std::vector<std::optional<T>> Items;
        };

        static u32 NextTypeIndex();

        template <typename First, typename Second, typename Visit>
        static void VisitBoth(EntityId entity, First* first, Second* second, Visit& visit) {
            if (first && second) {
                visit(entity, *first, *second);
            }
        }

        template <typename T>
        std::vector<std::optional<T>>& Items() {
            static const u32 type = NextTypeIndex();
            if (Pools.size() <= type) {
                Pools.resize(type + 1);
            }
            if (!Pools[type]) {
                Pools[type] = std::make_unique<TypedPool<T>>();
            }
            return static_cast<TypedPool<T>&>(*Pools[type]).Items;
        }

    private:
        std::vector<std::unique_ptr<Pool>> Pools;
        u32 EntityCount = 0;
    };

}  // namespace bfrost::scene
