#ifndef OOD_ECS_ORGANISM_SPAWNER_H
#define OOD_ECS_ORGANISM_SPAWNER_H

#include <optional>
#include <random>
#include "../common/organismtemplate.h"
#include "../common/random.h"
#include "../component/position.h"
#include "../registry/registry.h"

class OrganismSpawner
{
public:
    OrganismSpawner(Registry& registry, const int worldWidth, const int worldHeight)
        : m_registry(registry), m_worldWidth(worldWidth), m_worldHeight(worldHeight)
    {
    }

    bool IsInsideWorld(const Position& position) const {
        return position.GetX() >= 0 && position.GetX() <= m_worldWidth && position.GetY() >= 0 && position.GetY() <= m_worldHeight;
    }

    std::optional<Entity> SpawnAt(const Position& position, const OrganismTemplate type) const {
        if (!IsInsideWorld(position)) {
            return std::nullopt;
        }
        switch (type) {
            case OrganismTemplate::Plant:
                return m_registry.SpawnPlant(position);
            case OrganismTemplate::Herbivore:
                return m_registry.SpawnHerbivore(position);
            case OrganismTemplate::Predator:
                return m_registry.SpawnPredator(position);
        }
        return std::nullopt;
    }

    Position RandomPosition(std::mt19937& generator) const {
        const double x = RandomUnit(generator) * m_worldWidth;
        const double y = RandomUnit(generator) * m_worldHeight;
        return Position(x, y);
    }

private:
    Registry& m_registry;
    const int m_worldWidth;
    const int m_worldHeight;
};

#endif // OOD_ECS_ORGANISM_SPAWNER_H
