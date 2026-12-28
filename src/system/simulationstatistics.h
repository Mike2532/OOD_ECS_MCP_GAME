#ifndef OOD_ECS_SIMULATIONSTATISTICS_H
#define OOD_ECS_SIMULATIONSTATISTICS_H

#include <cstddef>
#include "../component/diet.h"
#include "../component/energy.h"
#include "../component/movement.h"
#include "../component/photosynthesis.h"
#include "../registry/registry.h"

struct SimulationStatistics
{
    std::size_t alive = 0;
    std::size_t photosynthesis = 0;
    std::size_t plantDiet = 0;
    std::size_t animalDiet = 0;
    std::size_t movement = 0;
};

class SimulationStatisticsSystem
{
public:
    SimulationStatistics Run(Registry& registry) {
        SimulationStatistics statistics;
        registry.Each<Energy>([&](const Entity entity, const Energy& energy) {
            CountOrganism(registry, entity, energy, statistics);
        });
        return statistics;
    }

private:
    static void CountOrganism(Registry& registry, Entity entity, const Energy& energy, SimulationStatistics& statistics) {
        if (energy.GetCurrentEnergy() <= 0) {
            return;
        }

        ++statistics.alive;
        statistics.photosynthesis += registry.HasComponent<Photosynthesis>(entity);
        statistics.movement += registry.HasComponent<Movement>(entity);
        if (registry.HasComponent<Diet>(entity)) {
            const auto& diet = registry.GetComponent<Diet>(entity);
            statistics.plantDiet += diet.CanEat(FoodType::Plant);
            statistics.animalDiet += diet.CanEat(FoodType::Animal);
        }
    }
};

#endif //OOD_ECS_SIMULATIONSTATISTICS_H
