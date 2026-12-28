#ifndef OOD_ECS_SPAWN_HANDLER_H
#define OOD_ECS_SPAWN_HANDLER_H

#include <nlohmann/json.hpp>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../../common/config.h"
#include "../../common/organismtemplate.h"
#include "../../component/position.h"
#include "../../registry/registry.h"
#include "../../world/organismspawner.h"

struct SpawnedOrganism
{
    Entity entity;
    Position position;
};

class SpawnHandler
{
public:
    SpawnHandler(Registry& registry, const Config& config)
        : m_spawner(registry, config.worldWidth, config.worldHeight)
    {
    }

    nlohmann::json SpawnRandom(const nlohmann::json& args) const {
        const auto type = ParseType(args.at("type").get<std::string>());
        const auto count = ParseCount(args);
        auto spawned = SpawnRandom(type, count);
        return FormatResult(spawned);
    }

    nlohmann::json SpawnAt(const nlohmann::json& args) const {
        const auto type = ParseType(args.at("type").get<std::string>());
        const auto count = ParseCount(args);
        auto spawned = SpawnAt(type, ParsePositions(args.at("coordinates"), count));
        return FormatResult(spawned);
    }

private:
    static constexpr int m_maxCount = 70;
    OrganismSpawner m_spawner;

    static OrganismTemplate ParseType(const std::string& type) {
        if (type == "plant") {
            return OrganismTemplate::Plant;
        }
        if (type == "herbivore") {
            return OrganismTemplate::Herbivore;
        }
        if (type == "predator") {
            return OrganismTemplate::Predator;
        }
        throw std::invalid_argument("type must be plant, herbivore, or predator");
    }

    static std::size_t ParseCount(const nlohmann::json& args) {
        const auto& count = args.at("count");
        if (!count.is_number_integer() || count < 1 || count > m_maxCount) {
            throw std::invalid_argument("count must be an integer between 1 and " + std::to_string(m_maxCount));
        }
        return count.get<std::size_t>();
    }

    static std::vector<Position> ParsePositions(const nlohmann::json& coordinates, const std::size_t count) {
        if (!coordinates.is_array() || coordinates.size() != count) {
            throw std::invalid_argument("coordinates must contain exactly count positions");
        }
        std::vector<Position> positions;
        positions.reserve(count);
        for (const auto& coordinate : coordinates) {
            positions.emplace_back(coordinate.at("x").get<double>(), coordinate.at("y").get<double>());
        }
        return positions;
    }

    static nlohmann::json FormatResult(const std::vector<SpawnedOrganism>& organisms) {
        nlohmann::json entities = nlohmann::json::array();
        for (const auto& organism : organisms) {
            entities.push_back({{"id", organism.entity}, {"x", organism.position.GetX()}, {"y", organism.position.GetY()}});
        }
        return {{"count", entities.size()}, {"entities", std::move(entities)}};
    }

    std::vector<SpawnedOrganism> SpawnRandom(const OrganismTemplate type, const std::size_t count) const {
        std::mt19937 generator(std::random_device{}());
        std::vector<Position> positions;
        positions.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            positions.push_back(m_spawner.RandomPosition(generator));
        }
        return SpawnAt(type, positions);
    }

    std::vector<SpawnedOrganism> SpawnAt(const OrganismTemplate type, const std::vector<Position>& positions) const {
        ValidatePositions(positions);
        std::vector<SpawnedOrganism> entities;
        entities.reserve(positions.size());
        for (const auto& position : positions) {
            const auto entity = m_spawner.SpawnAt(position, type);
            if (!entity) {
                throw std::invalid_argument("invalid organism type or coordinates");
            }
            entities.push_back({*entity, position});
        }
        return entities;
    }

    void ValidatePositions(const std::vector<Position>& positions) const {
        for (const auto& position : positions) {
            if (!m_spawner.IsInsideWorld(position)) {
                throw std::invalid_argument("coordinates must be inside the world");
            }
        }
    }
};

#endif // OOD_ECS_SPAWN_HANDLER_H
