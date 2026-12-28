#ifndef OOD_ECS_WORLD_INFO_HANDLER_H
#define OOD_ECS_WORLD_INFO_HANDLER_H

#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include "../../system/simulationstatistics.h"
#include "../../world/world.h"

class WorldInfoHandler
{
public:
    WorldInfoHandler(World& world, Registry& registry)
        : m_world(world), m_registry(registry)
    {
    }

    nlohmann::json GetWorldInfo(const nlohmann::json& args) const {
        if (!args.is_object() || !args.empty()) {
            throw std::invalid_argument("GetWorldInfo takes no arguments");
        }

        const auto& display = m_world.GetDisplay();
        const auto statistics = SimulationStatisticsSystem{}.Run(m_registry);
        return {
            {"paused", display.paused},
            {"elapsedTime", display.elapsedTime.count()},
            {"speed", display.speed},
            {"alive", statistics.alive},
            {"photosynthesis", statistics.photosynthesis},
            {"plantDiet", statistics.plantDiet},
            {"animalDiet", statistics.animalDiet},
            {"movement", statistics.movement},
            {"selectedTemplate", GetTemplateName(display.selectedTemplate)}
        };
    }

private:
    World& m_world;
    Registry& m_registry;

    static std::string GetTemplateName(const OrganismTemplate organismTemplate) {
        switch (organismTemplate) {
            case OrganismTemplate::Plant: return "Plant";
            case OrganismTemplate::Herbivore: return "Herbivore";
            case OrganismTemplate::Predator: return "Predator";
            default:
                throw std::runtime_error("Unknown OrganismTemplate value");
        }
    }
};

#endif // OOD_ECS_WORLD_INFO_HANDLER_H
