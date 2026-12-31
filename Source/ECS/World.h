#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <tuple>
#include <typeindex>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace DX12GameEngine::ECS
{
    /** @brief 생성한 World 안에서만 유효한 식별자. 세대 0은 무효입니다. */
    struct Entity
    {
        uint32_t index = 0;
        uint32_t generation = 0;
        bool operator==(const Entity&) const = default;
    };

    namespace Detail
    {
        constexpr uint32_t kInvalid = UINT32_MAX;

        // 마지막 세대는 순환시키지 않고 슬롯을 폐기합니다.
        constexpr uint32_t NextGeneration(uint32_t generation) noexcept
        {
            return generation == UINT32_MAX ? 0 : generation + 1;
        }

        struct PoolBase
        {
            virtual ~PoolBase() = default;
            virtual bool Remove(Entity entity) noexcept = 0;
            std::vector<Entity> entities;
        };

        template<class T>
        class Pool final : public PoolBase
        {
            static_assert(std::is_same_v<T, std::remove_cvref_t<T>>);
            static_assert(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_assignable_v<T>);

            // bool도 vector<bool>의 프록시 대신 실제 값의 주소를 제공합니다.
            struct Row { T value; };

        public:
            T* Find(Entity entity) noexcept
            {
                if (entity.index >= m_sparse.size()) return nullptr;
                const auto pos = m_sparse[entity.index];
                if (pos >= entities.size() || entities[pos] != entity) return nullptr;
                return std::addressof(m_rows[pos].value);
            }

            void Insert(Entity entity, T&& value)
            {
                if (entity.index >= m_sparse.size())
                    m_sparse.resize(static_cast<size_t>(entity.index) + 1, kInvalid);

                entities.push_back(entity);
                try
                {
                    m_rows.push_back(Row{std::move(value)});
                }
                catch (...)
                {
                    entities.pop_back();
                    throw;
                }
                m_sparse[entity.index] = static_cast<uint32_t>(entities.size() - 1);
            }

            bool Remove(Entity entity) noexcept override
            {
                if (!Find(entity)) return false;
                const auto pos = m_sparse[entity.index];
                if (pos != entities.size() - 1)
                {
                    entities[pos] = entities.back();
                    m_rows[pos] = std::move(m_rows.back());
                    m_sparse[entities[pos].index] = pos;
                }
                entities.pop_back();
                m_rows.pop_back();
                m_sparse[entity.index] = kInvalid;
                return true;
            }

        private:
            std::vector<uint32_t> m_sparse;
            std::vector<Row> m_rows;
        };
    }

    /** @brief 단일 스레드용 엔티티와 컴포넌트 소유자입니다. */
    class World final
    {
    public:
        World() = default;
        World(const World&) = delete;
        World& operator=(const World&) = delete;

        /** @brief 슬롯을 할당합니다. 순회 중이거나 슬롯이 고갈되면 무효 ID를 반환합니다. */
        [[nodiscard]] Entity Create();

        /** @brief 슬롯의 생존 여부와 세대를 함께 검사합니다. */
        [[nodiscard]] bool IsAlive(Entity entity) const noexcept;

        /** @brief 모든 컴포넌트를 제거합니다. 순회 중이거나 무효 ID이면 실패합니다. */
        bool Destroy(Entity entity) noexcept;

        /** @brief 현재 World에 없는 타입이면 풀을 생성합니다. 중복 추가는 거부합니다. */
        template<class T, class... Args>
        bool Add(Entity entity, Args&&... args)
        {
            if (m_state != State::Idle || !IsAlive(entity) || TryGet<T>(entity)) return false;
            Guard guard(m_state, State::Mutating);
            T value(std::forward<Args>(args)...);
            auto* pool = FindPool<T>();
            if (!pool)
            {
                auto owner = std::make_unique<Detail::Pool<T>>();
                pool = owner.get();
                m_pools.emplace(typeid(T), std::move(owner));
            }
            pool->Insert(entity, std::move(value));
            return true;
        }

        /** @brief 순회 중이거나 해당 컴포넌트가 없으면 false를 반환합니다. */
        template<class T>
        bool Remove(Entity entity) noexcept
        {
            if (m_state != State::Idle || !IsAlive(entity)) return false;
            Guard guard(m_state, State::Mutating);
            auto* pool = FindPool<T>();
            return pool && pool->Remove(entity);
        }

        /** @brief 다음 구조 변경 전까지 유효한 비소유 포인터를 반환합니다. */
        template<class T>
        T* TryGet(Entity entity) noexcept
        {
            if (m_state == State::Mutating) return nullptr;
            auto* pool = FindPool<T>();
            return pool && IsAlive(entity) ? pool->Find(entity) : nullptr;
        }

        /** @brief 서로 다른 타입의 교집합을 순회합니다. 콜백은 Entity와 타입 순서의 참조를 받습니다. */
        template<class... Ts, class Func>
        void Query(Func&& visit)
        {
            static_assert(sizeof...(Ts) > 0);
            if (m_state == State::Mutating) return;
            auto pools = std::tuple{FindPool<Ts>()...};
            const std::array<const Detail::PoolBase*, sizeof...(Ts)> candidates{
                std::get<Detail::Pool<Ts>*>(pools)...};
            if (std::find(candidates.begin(), candidates.end(), nullptr) != candidates.end()) return;

            const auto* smallest = *std::min_element(candidates.begin(), candidates.end(),
                [](auto* a, auto* b) { return a->entities.size() < b->entities.size(); });
            Guard guard(m_state, State::Querying);
            for (const Entity entity : smallest->entities)
            {
                auto values = std::tuple{std::get<Detail::Pool<Ts>*>(pools)->Find(entity)...};
                if ((std::get<Ts*>(values) && ...))
                    visit(Entity{entity}, *std::get<Ts*>(values)...);
            }
        }

    private:
        enum class State { Idle, Querying, Mutating };

        struct Guard
        {
            State& current;
            State previous;
            Guard(State& state, State next) : current(state), previous(std::exchange(state, next)) {}
            ~Guard() { current = previous; }
        };

        struct Slot
        {
            uint32_t generation = 1;
            uint32_t next = Detail::kInvalid;
            bool alive = true;
        };

        template<class T>
        Detail::Pool<T>* FindPool() noexcept
        {
            const auto it = m_pools.find(typeid(T));
            return it == m_pools.end() ? nullptr : static_cast<Detail::Pool<T>*>(it->second.get());
        }

        std::vector<Slot> m_slots;
        uint32_t m_free = Detail::kInvalid;
        State m_state = State::Idle;
        std::unordered_map<std::type_index, std::unique_ptr<Detail::PoolBase>> m_pools;
    };
}
