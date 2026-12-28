#ifndef OOD_ECS_FEEDINGSYSTEM_H
#define OOD_ECS_FEEDINGSYSTEM_H

#include <algorithm>
#include "../common/time.h"
#include "../component/energy.h"
#include "helper/target.h"

class FeedingSystem
{
public:
    static void Run(Registry& registry, const Time& dt, const double timeMultiplayer = 1) {
        auto timePassed = dt.count() * timeMultiplayer;
        auto fn = [&registry, timePassed](const Entity entity, const Diet& diet, const Position& position, Energy& energy) {
            FeedEntity(registry, entity, diet, position, energy, timePassed);
        };
        registry.Each<Diet, Position, Energy>(fn);
    }

private:
    static void FeedEntity(Registry& registry, const Entity entity, const Diet& diet, const Position& position, Energy& energy, const double timePassed) {
        if (energy.GetCurrentEnergy() >= energy.GetMaxEnergy()) {
            return;
        }
        const auto food = FindNearestEdibleEntity(registry, entity, diet, position);
        if (!food) {
            return;
        }

        auto& foodEnergy = registry.GetComponent<Energy>(food.value());
        const auto amount = diet.GetEnergyPerSecond() * timePassed;
        if (registry.HasComponent<Toxicity>(food.value()) && !registry.HasComponent<ToxicityResistance>(entity)) {
            ConsumeToxicFood(foodEnergy, energy, amount);
        } else {
            TransferFoodEnergy(foodEnergy, energy, amount);
        }
    }

    static std::optional<Entity> FindNearestEdibleEntity(Registry& registry, const Entity entity, const Diet& diet, const Position& position) {
        const auto nearby = registry.FindNearby(position, diet.GetEatingRadius());
        std::optional<Entity> nearest = std::nullopt;
        auto nearestDistance = std::numeric_limits<double>::infinity();
        for (const Entity candidate : nearby) {
            const bool isInedible = candidate == entity || !CanEat(registry, candidate, diet) || !registry.HasComponent<Energy>(candidate) || !(registry.GetComponent<Energy>(candidate).GetCurrentEnergy() > 0);
            if (isInedible) {
                continue;
            }

            const auto distance = GetDistance(position, registry.GetComponent<Position>(candidate));
            if (distance < nearestDistance) {
                nearestDistance = distance;
                nearest = candidate;
            }
        }
        return nearest;
    }

    static void TransferFoodEnergy(Energy& food, Energy& eater, const double amount) {
        const auto transferred = std::min({amount, food.GetCurrentEnergy(), eater.GetMaxEnergy() - eater.GetCurrentEnergy()});
        food.ConsumeEnergy(transferred);
        eater.AddEnergy(transferred);
    }

    static void ConsumeToxicFood(Energy& food, Energy& eater, const double amount) {
        const auto consumed = std::min(amount, food.GetCurrentEnergy());
        food.ConsumeEnergy(consumed);
        eater.ConsumeEnergy(consumed);
    }
};


#endif //OOD_ECS_FEEDINGSYSTEM_H
