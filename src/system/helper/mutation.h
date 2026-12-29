#ifndef OOD_ECS_MUTATION_H
#define OOD_ECS_MUTATION_H

#include <random>
#include "../../common/config.h"
#include "../../common/random.h"
#include "../../registry/registry.h"

enum class MutationComponent{Photosynthesis, Diet, Flee, Movement, Metabolism, FoodType, Reproduction, Toxicity, ToxicityResistance};

template <typename Component>
void ToggleComponent(Registry& registry, Entity entity, const Component& component) {
    if (registry.HasComponent<Component>(entity)) {
        registry.RemoveComponent<Component>(entity);
    } else {
        registry.AddComponent(entity, component);
    }
}

inline void ToggleMovement(Registry& registry, Entity entity) {
    if (registry.HasComponent<Movement>(entity)) {
        registry.RemoveComponent<Movement>(entity);
        registry.RemoveComponent<Velocity>(entity);
        registry.RemoveComponent<Direction>(entity);
    } else {
        registry.AddMovementComponents(entity, 30, 0.02);
    }
}

inline FoodType RandomFoodType(std::mt19937& generator) {
    return generator() % 2 == 0 ? FoodType::Plant : FoodType::Animal;
}

inline void ToggleMutationComponent(Registry& registry, const Entity entity, const MutationComponent component, std::mt19937& generator) {
    switch (component) {
        case MutationComponent::Photosynthesis:
            ToggleComponent(registry, entity, Photosynthesis(4));
            break;
        case MutationComponent::Diet:
            ToggleComponent(registry, entity, Diet({RandomFoodType(generator)}, 125, 12, 8));
            break;
        case MutationComponent::Flee:
            ToggleComponent(registry, entity, Flee(100, 42));
            break;
        case MutationComponent::Movement:
            ToggleMovement(registry, entity);
            break;
        case MutationComponent::Metabolism:
            ToggleComponent(registry, entity, Metabolism(0.5));
            break;
        case MutationComponent::FoodType:
            ToggleComponent(registry, entity, RandomFoodType(generator));
            break;
        case MutationComponent::Reproduction: {
            const auto maxEnergy = registry.GetComponent<Energy>(entity).GetMaxEnergy();
            ToggleComponent(registry, entity, Reproduction(maxEnergy * 0.6, Time{10}, 1, maxEnergy / 2, 15, ReproductionMethod::Reproduction));
            break;
        }
        case MutationComponent::Toxicity:
            ToggleComponent(registry, entity, Toxicity{});
            break;
        case MutationComponent::ToxicityResistance:
            ToggleComponent(registry, entity, ToxicityResistance{});
            break;
    }
}

inline void MutateComponent(Registry& registry, Entity entity, std::mt19937& generator) {
    constexpr auto mutationCount = static_cast<unsigned>(MutationComponent::ToxicityResistance) + 1;
    ToggleMutationComponent(registry, entity, static_cast<MutationComponent>(generator() % mutationCount), generator);
}

inline void MutateOffspring(Registry& registry, Entity entity, const Config& config, std::mt19937& generator) {
    if (RandomUnit(generator) < config.mutationProbability) {
        MutateComponent(registry, entity, generator);
    }
}

#endif //OOD_ECS_MUTATION_H
