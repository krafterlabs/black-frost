#pragma once

#include <base/assertMacros.h>
#include <math/types/transform.h>

#include <deque>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace bfrost::world
{

    struct EntityId
    {
    public:
        u32 Index = 0;
        u32 Generation = 0;

        bool operator==(const EntityId&) const = default;
    };

    struct ModelId
    {
    public:
        u32 Index = 0;
    };

    struct Shape
    {
    public:
        Color Tint{};
        ModelId Model{};
        bool IsHidden = false;
    };

    struct Name
    {
    public:
        std::string Text;
    };

    struct Parent
    {
    public:
        EntityId Of{};
    };

    class World
    {
    public:
        EntityId Create();
        void Destroy(EntityId entity);
        void DestroyLater(EntityId entity);
        void ApplyDeferred();
        bool IsAlive(EntityId entity) const;
        u32 Size() const;

        template <typename T>
        T& Add(EntityId entity, T component) [[clang::lifetimebound]]
        {
            BFROST_VERIFY(IsAlive(entity));
            return Items<T>().Add(entity, std::move(component));
        }

        template <typename T>
        void Remove(EntityId entity)
        {
            BFROST_VERIFY(Looping == 0);
            if (IsAlive(entity))
            {
                Items<T>().Remove(entity.Index);
            }
        }

        template <typename T>
        T* Find(EntityId entity) [[clang::lifetimebound]]
        {
            return Items<T>().Find(entity);
        }

        template <typename Visit>
        void EachAlive(Visit&& visit) const
        {
            for (u32 index = 1; index < Generations.size(); ++index)
            {
                if (Generations[index] % 2 == 1)
                {
                    visit(EntityId{index, Generations[index]});
                }
            }
        }

        template <typename... Components, typename Visit>
        void Each(Visit&& visit)
        {
            ++Looping;
            EachOf<Components...>(visit);
            --Looping;
        }

    private:
        struct Pool
        {
        public:
            virtual ~Pool() = default;
            virtual void Remove(u32 index) = 0;
        };

        template <typename T>
        struct TypedPool : public Pool
        {
        public:
            std::vector<u32> Slots;
            std::deque<EntityId> Owners;
            std::deque<T> Values;

            T* Find(EntityId entity)
            {
                if (entity.Index >= Slots.size() || Slots[entity.Index] == 0)
                {
                    return nullptr;
                }

                const u32 at = Slots[entity.Index] - 1;
                return Owners[at] == entity ? &Values[at] : nullptr;
            }

            T& Add(EntityId entity, T component)
            {
                if (T* present = Find(entity))
                {
                    return *present = std::move(component);
                }

                if (Slots.size() <= entity.Index)
                {
                    Slots.resize(entity.Index + 1);
                }

                Owners.push_back(entity);
                Values.push_back(std::move(component));
                Slots[entity.Index] = static_cast<u32>(Values.size());
                return Values.back();
            }

            void Remove(u32 index) override
            {
                if (index >= Slots.size() || Slots[index] == 0)
                {
                    return;
                }

                const u32 at = Slots[index] - 1;
                if (at + 1 != Values.size())
                {
                    Owners[at] = Owners.back();
                    Values[at] = std::move(Values.back());
                    Slots[Owners[at].Index] = at + 1;
                }

                Owners.pop_back();
                Values.pop_back();
                Slots[index] = 0;
            }
        };

        static u32 NextTypeIndex();

        template <typename First, typename... Rest, typename Visit>
        void EachOf(Visit& visit)
        {
            TypedPool<First>& first = Items<First>();
            const usize count = first.Values.size();
            for (usize at = 0; at < count; ++at)
            {
                const EntityId entity = first.Owners[at];
                if ((... && (Find<Rest>(entity) != nullptr)))
                {
                    visit(entity, first.Values[at], *Find<Rest>(entity)...);
                }
            }
        }

        template <typename T>
        TypedPool<T>& Items()
        {
            static const u32 type = NextTypeIndex();
            if (Pools.size() <= type)
            {
                Pools.resize(type + 1);
            }

            if (!Pools[type])
            {
                Pools[type] = std::make_unique<TypedPool<T>>();
            }

            return static_cast<TypedPool<T>&>(*Pools[type]);
        }

    private:
        std::vector<std::unique_ptr<Pool>> Pools;
        std::vector<u32> Generations{0};
        std::vector<u32> Free;
        std::vector<EntityId> Doomed;
        u32 Looping = 0;
    };

}  // namespace bfrost::world
