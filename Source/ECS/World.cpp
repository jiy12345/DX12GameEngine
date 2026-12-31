#include "World.h"

namespace DX12GameEngine::ECS
{
    Entity World::Create()
    {
        if (m_state != State::Idle) return {};
        if (m_free == Detail::kInvalid)
        {
            if (m_slots.size() >= Detail::kInvalid) return {};
            m_slots.emplace_back();
            return {static_cast<uint32_t>(m_slots.size() - 1), 1};
        }

        const auto index = m_free;
        auto& slot = m_slots[index];
        m_free = slot.next;
        slot.alive = true;
        return {index, slot.generation};
    }

    bool World::IsAlive(Entity entity) const noexcept
    {
        return entity.index < m_slots.size() && m_slots[entity.index].alive &&
            m_slots[entity.index].generation == entity.generation;
    }

    bool World::Destroy(Entity entity) noexcept
    {
        if (m_state != State::Idle || !IsAlive(entity)) return false;
        Guard guard(m_state, State::Mutating);
        for (auto& entry : m_pools)
            entry.second->Remove(entity);

        auto& slot = m_slots[entity.index];
        slot.alive = false;
        slot.generation = Detail::NextGeneration(slot.generation);
        if (slot.generation != 0)
        {
            slot.next = m_free;
            m_free = entity.index;
        }
        return true;
    }
}
