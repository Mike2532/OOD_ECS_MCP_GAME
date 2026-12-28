#ifndef OOD_ECS_REPRODUCTIONSYSTEM_H
#define OOD_ECS_REPRODUCTIONSYSTEM_H

#include <algorithm>
#include <memory>
#include <optional>
#include <random>
#include <stdexcept>
#include <vector>
#include "../common/config.h"
#include "../common/time.h"
#include "../registry/registry.h"
#include "helper/mutation.h"

class ReproductionSystem
{
public:
    static void Run(Registry& registry, const Time& dt, const Config& config, const std::shared_ptr<std::mt19937>& generator, const double timeMultiplayer = 1) {
        if (!generator) {
            throw std::invalid_argument("Random generator must not be null");
        }

        std::vector<Entity> ready;
        registry.Each<Reproduction, Energy, Position>([&](const Entity entity, Reproduction& reproduction, const Energy& energy, const Position&) {
            reproduction.AdvanceTime(dt * timeMultiplayer);
            if (IsReadyToReproduce(reproduction, energy, config)) {
                ready.push_back(entity);
            }
        });

        std::ranges::sort(ready);
        for (const Entity entity : ready) {
            ReproduceEntity(registry, entity, config, *generator);
        }
    }

private:
    static bool IsReadyToReproduce(const Reproduction& reproduction, const Energy& energy, const Config& config) {
        const auto threshold = std::max(reproduction.GetEnergyThreshold(), energy.GetMaxEnergy() * config.reproductionEnergyThresholdFraction);
        return reproduction.IsIntervalPassed() && energy.GetCurrentEnergy() > threshold && energy.GetCurrentEnergy() > 0;
    }

    static bool IsPlantOvercrowded(Registry& registry, const Entity entity, const Config& config) {
        if (!registry.HasComponent<PlantTag>(entity)) {
            return false;
        }

        const auto& position = registry.GetComponent<Position>(entity);
        const auto nearby = registry.FindNearby(position, config.plantDensityRadius);
        const auto plantCount = std::count_if(nearby.begin(), nearby.end(), [&](Entity candidate) {
            return registry.HasComponent<PlantTag>(candidate) && registry.HasComponent<Energy>(candidate) && registry.GetComponent<Energy>(candidate).GetCurrentEnergy() > 0;
        });
        return plantCount >= config.maxPlantsInRadius;
    }

    static std::vector<Position> FindOffspringPositions(const Position& parent, const Reproduction& reproduction, const Config& config) {
        const auto x = parent.GetX();
        const auto y = parent.GetY();
        if (x < 0 || x > config.worldWidth || y < 0 || y > config.worldHeight || reproduction.GetSpawnRadius() < 0) {
            return {};
        }

        const auto offset = reproduction.GetSpawnRadius() / 2;
        const Position right(std::min(x + offset, static_cast<double>(config.worldWidth)), y);
        const Position left(std::max(x - offset, 0.0), y);
        if (reproduction.GetMethod() != ReproductionMethod::Division) {
            return {right.GetX() != x ? right : left};
        }

        if (left.GetX() == right.GetX()) {
            return {};
        }
        return {left, right};
    }

    static std::optional<Entity> SpawnOffspring(Registry& registry, const Entity parent, const Position& position, const double initialEnergy, const double maxEnergy) {
        if (registry.HasComponent<PlantTag>(parent)) {
            return registry.SpawnPlant(position, initialEnergy, maxEnergy);
        }
        if (registry.HasComponent<HerbivoreTag>(parent)) {
            return registry.SpawnHerbivore(position, initialEnergy, maxEnergy);
        }
        if (registry.HasComponent<PredatorTag>(parent)) {
            return registry.SpawnPredator(position, initialEnergy, maxEnergy);
        }
        return std::nullopt;
    }

    static void ReproduceEntity(Registry& registry, Entity entity, const Config& config, std::mt19937& generator) {
        auto& reproduction = registry.GetComponent<Reproduction>(entity);
        if (IsPlantOvercrowded(registry, entity, config)) {
            reproduction.ResetTimer();
            return;
        }

        const auto positions = FindOffspringPositions(registry.GetComponent<Position>(entity), reproduction, config);
        if (positions.empty()) {
            return;
        }

        auto& energy = registry.GetComponent<Energy>(entity);
        const auto offspringEnergy = energy.GetCurrentEnergy() / 2;
        for (const auto& position : positions) {
            const auto child = SpawnOffspring(registry, entity, position, offspringEnergy, energy.GetMaxEnergy());
            if (!child) {
                return;
            }
            MutateOffspring(registry, *child, config, generator);
        }

        if (reproduction.GetMethod() == ReproductionMethod::Division) {
            registry.RemoveEntity(entity);
        } else {
            energy.ConsumeEnergy(offspringEnergy);
            reproduction.ResetTimer();
        }
    }

};


#endif //OOD_ECS_REPRODUCTIONSYSTEM_H
