#ifndef OOD_ECS_COMPONENTPOOL_H
#define OOD_ECS_COMPONENTPOOL_H

#include <unordered_map>
#include "../entitity/entity.h"

class IComponentPool
{
public:
    virtual ~IComponentPool() = default;
    virtual void RemoveEntity(Entity entity) = 0;
};

template <typename T>
class ComponentPool final : public IComponentPool
{
public:
    void Add(Entity entity, const T& component) {
        m_components.insert_or_assign(entity, component);
    }

    bool Has(Entity entity) const {
        return m_components.contains(entity);
    }

    void RemoveEntity(Entity entity) override {
        m_components.erase(entity);
    }

    T& Get(Entity entity) {
        return m_components.at(entity);
    }

    std::unordered_map<Entity, T>& GetAll() {
        return m_components;
    }

private:
    std::unordered_map<Entity, T> m_components;
};

#endif //OOD_ECS_COMPONENTPOOL_H
