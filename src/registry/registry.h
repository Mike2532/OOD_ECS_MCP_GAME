#ifndef OOD_ECS_REGISTRY_H
#define OOD_ECS_REGISTRY_H

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <tuple>
#include <type_traits>
#include <typeindex>
#include <vector>
#include "componentpool.h"
#include "entityfactory.h"
#include "../common/config.h"
#include "../component/diet.h"
#include "../entitity/entity.h"
#include "../world/spatialgrid.h"

class Registry
{
public:
    Entity CreateEntity() {
        return m_nextEntity++;
    }

    Entity SpawnPlant(const Position& position, const double initialEnergy = m_InitialEnergy, const double maxEnergy = m_MaxEnergy) {
        return m_entityFactory.SpawnPlant(*this, position, initialEnergy, maxEnergy);
    }

    Entity SpawnHerbivore(const Position& position, const double initialEnergy = m_InitialEnergy, const double maxEnergy = m_MaxEnergy) {
        return m_entityFactory.SpawnHerbivore(*this, position, initialEnergy, maxEnergy);
    }

    Entity SpawnPredator(const Position& position, const double initialEnergy = m_InitialEnergy, const double maxEnergy = m_MaxEnergy) {
        return m_entityFactory.SpawnPredator(*this, position, initialEnergy, maxEnergy);
    }

    void ConfigureGrid(const int blockSize) {
        SpatialGrid grid(blockSize);
        const auto pool = GetPool<Position>();
        if (pool) {
            for (const auto& [entity, position] : pool->GetAll()) {
                grid.AddEntity(entity, position);
            }
        }
        m_spatialGrid = std::move(grid);
    }

    void RemoveEntity(const Entity entity) {
        const auto positionPool = GetPool<Position>();
        if (positionPool && positionPool->Has(entity)) {
            m_spatialGrid.RemoveEntity(entity, positionPool->Get(entity));
        }
        for (auto& [type, pool] : m_components) {
            pool->RemoveEntity(entity);
        }
    }

    void Clear() {
        m_components.clear();
        m_spatialGrid.Clear();
        m_nextEntity = 0;
    }

    template <typename T>
    void AddComponent(Entity entity, const T& component) {
        m_nextEntity = std::max(m_nextEntity, entity);
        auto pool = GetOrCreatePool<T>();
        if constexpr (std::is_same_v<T, Position>) {
            if (pool->Has(entity)) {
                m_spatialGrid.MoveEntity(entity, pool->Get(entity), component);
            } else {
                m_spatialGrid.AddEntity(entity, component);
            }
        }
        pool->Add(entity, component);
    }

    template <typename T>
    void RemoveComponent(Entity entity) {
        auto pool = GetPool<T>();
        if (!pool || !pool->Has(entity)) {
            return;
        }
        if constexpr (std::is_same_v<T, Position>) {
            m_spatialGrid.RemoveEntity(entity, pool->Get(entity));
        }
        pool->RemoveEntity(entity);
    }

    void AddMovementComponents(const Entity entity, const double normalSpeed, const double energyPerMeter) {
        m_entityFactory.AddMovementComponents(*this, entity, normalSpeed, energyPerMeter);
    }

    std::vector<Entity> FindNearby(const Position& center, const double radius) const {
        auto entities = m_spatialGrid.FindCandidates(center, radius);
        const auto positionPool = GetPool<Position>();
        if (positionPool) {
            std::size_t count = 0;
            for (const Entity entity : entities) {
                const auto& position = positionPool->Get(entity);
                if (std::hypot(position.GetX() - center.GetX(), position.GetY() - center.GetY()) > radius) {
                    continue;
                }
                entities[count++] = entity;
            }
            entities.resize(count);
        }
        return entities;
    }

    template <typename T>
    T& GetComponent(Entity entity) {
        return GetOrCreatePool<T>()->Get(entity);
    }

    template <typename T>
    bool HasComponent(Entity entity) const {
        auto pool = GetPool<T>();
        return pool && pool->Has(entity);
    }

    template <typename T, typename ...Rest, typename Func>
    void Each(Func&& func) {
        auto pools = std::make_tuple(GetPool<T>(), GetPool<Rest>()...);
        std::apply([&](const auto&... pool) {
            if ((!pool || ...)) {
                return;
            }
            if constexpr (sizeof...(Rest) == 0) {
                for (auto& [entity, component] : std::get<0>(pools)->GetAll()) {
                    func(entity, component);
                }
            } else {
                EachFromSmallest(func, pool...);
            }
        }, pools);
    }

private:
    static constexpr double m_InitialEnergy = 50;
    static constexpr double m_MaxEnergy = 100;

    EntityFactory<Registry> m_entityFactory;
    std::unordered_map<std::type_index, std::shared_ptr<IComponentPool>> m_components;
    SpatialGrid m_spatialGrid{Config{}.blockSize};
    Entity m_nextEntity = 0;

    template <typename Func, typename... Pools>
    static void EachFromSmallest(Func& func, const Pools&... pools) {
        const std::array sizes{pools->GetAll().size()...};
        const auto smallest = std::min_element(sizes.begin(), sizes.end());
        auto current = sizes.begin();
        auto visit = [&](const auto& pool) {
            if (current++ != smallest) {
                return;
            }
            for (const auto& [entity, component] : pool->GetAll()) {
                if ((pools->Has(entity) && ...)) {
                    func(entity, pools->Get(entity)...);
                }
            }
        };
        (visit(pools), ...);
    }

    template <typename T>
    std::shared_ptr<ComponentPool<T>> GetPool() const {
        std::type_index typeId(typeid(T));
        auto it = m_components.find(typeId);
        if (it == m_components.end()) {
            return nullptr;
        }
        return std::static_pointer_cast<ComponentPool<T>>(it->second);
    }

    template <typename T>
    std::shared_ptr<ComponentPool<T>> GetOrCreatePool() {
        auto pool = GetPool<T>();
        if (pool == nullptr) {
            pool = std::make_shared<ComponentPool<T>>();
            m_components[std::type_index(typeid(T))] = pool;
            return pool;
        }
        return pool;
    }

};

#endif //OOD_ECS_REGISTRY_H
