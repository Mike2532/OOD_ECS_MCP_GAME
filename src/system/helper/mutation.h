#ifndef OOD_ECS_MUTATION_H
#define OOD_ECS_MUTATION_H

#include <array>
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

inline void ToggleMutationComponent(Registry& registry, Entity entity, const MutationComponent component, std::mt19937& generator) {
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

constexpr std::array numericMutationComponents{
    MutationComponent::Photosynthesis, MutationComponent::Diet, MutationComponent::Flee,
    MutationComponent::Movement, MutationComponent::Metabolism, MutationComponent::Reproduction
};

inline bool HasNumericMutationComponent(const Registry& registry, const Entity entity, const MutationComponent component) {
    switch (component) {
        case MutationComponent::Photosynthesis:
            return registry.HasComponent<Photosynthesis>(entity);
        case MutationComponent::Diet:
            return registry.HasComponent<Diet>(entity);
        case MutationComponent::Flee:
            return registry.HasComponent<Flee>(entity);
        case MutationComponent::Movement:
            return registry.HasComponent<Movement>(entity);
        case MutationComponent::Metabolism:
            return registry.HasComponent<Metabolism>(entity);
        case MutationComponent::Reproduction:
            return registry.HasComponent<Reproduction>(entity);
        default:
            return false;
    }
}

inline void MultiplyMutationComponent(Registry& registry, Entity entity, MutationComponent component, const double factor) {
    switch (component) {
        case MutationComponent::Photosynthesis:
            registry.GetComponent<Photosynthesis>(entity).Multiply(factor);
            break;
        case MutationComponent::Diet:
            registry.GetComponent<Diet>(entity).Multiply(factor);
            break;
        case MutationComponent::Flee:
            registry.GetComponent<Flee>(entity).Multiply(factor);
            break;
        case MutationComponent::Movement:
            registry.GetComponent<Movement>(entity).Multiply(factor);
            registry.GetComponent<Velocity>(entity).Multiply(factor);
            break;
        case MutationComponent::Metabolism:
            registry.GetComponent<Metabolism>(entity).Multiply(factor);
            break;
        case MutationComponent::Reproduction:
            registry.GetComponent<Reproduction>(entity).Multiply(factor);
            break;
        default:
            break;
    }
}

inline void MutateComponent(Registry& registry, Entity entity, std::mt19937& generator) {
    const auto action = generator() % 3;
    std::array<MutationComponent, numericMutationComponents.size()> components{};
    std::size_t count = 0;
    for (const auto component : numericMutationComponents) {
        if (HasNumericMutationComponent(registry, entity, component)) {
            components[count++] = component;
        }
    }

    if (action == 0 || count == 0) {
        constexpr auto mutationCount = static_cast<unsigned>(MutationComponent::ToxicityResistance) + 1;
        ToggleMutationComponent(registry, entity, static_cast<MutationComponent>(generator() % mutationCount), generator);
        return;
    }

    const double factor = action == 1 ? 1.5 : 1.0 / 1.5;
    MultiplyMutationComponent(registry, entity, components[generator() % count], factor);
}

inline void MutateOffspring(Registry& registry, Entity entity, const Config& config, std::mt19937& generator) {
    if (RandomUnit(generator) < config.mutationProbability) {
        MutateComponent(registry, entity, generator);
    }
}

#endif //OOD_ECS_MUTATION_H
