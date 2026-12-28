#ifndef OOD_ECS_ENTITYFACTORY_H
#define OOD_ECS_ENTITYFACTORY_H

#include "../component/diet.h"
#include "../component/direction.h"
#include "../component/energy.h"
#include "../component/flee.h"
#include "../component/metabolism.h"
#include "../component/movement.h"
#include "../component/photosynthesis.h"
#include "../component/position.h"
#include "../component/renderable.h"
#include "../component/reproduction.h"
#include "../component/tags.h"
#include "../component/velocity.h"
#include "../entitity/entity.h"

template <typename RegistryType>
class EntityFactory
{
public:
    Entity SpawnPlant(RegistryType& registry, const Position& position, const double initialEnergy, const double maxEnergy) {
        const Entity entity = SpawnEntity<PlantTag>(registry, position, initialEnergy, maxEnergy);
        AddOrganismComponents(registry, entity, FoodType::Plant, maxEnergy, ReproductionMethod::Division, RenderShape::Triangle);
        registry.AddComponent(entity, Photosynthesis(m_plantPhotosynthesis));
        return entity;
    }

    Entity SpawnHerbivore(RegistryType& registry, const Position& position, const double initialEnergy, const double maxEnergy) {
        const Entity entity = SpawnEntity<HerbivoreTag>(registry, position, initialEnergy, maxEnergy);
        AddOrganismComponents(registry, entity, FoodType::Animal, maxEnergy, ReproductionMethod::Reproduction, RenderShape::Square);
        AddAnimalComponents(registry, entity, FoodType::Plant);
        registry.AddComponent(entity, Flee(m_herbivoreDangerRadius, m_herbivoreFleeSpeed));
        return entity;
    }

    Entity SpawnPredator(RegistryType& registry, const Position& position, const double initialEnergy, const double maxEnergy) {
        const Entity entity = SpawnEntity<PredatorTag>(registry, position, initialEnergy, maxEnergy);
        AddOrganismComponents(registry, entity, FoodType::Animal, maxEnergy, ReproductionMethod::Reproduction, RenderShape::Square);
        AddAnimalComponents(registry, entity, FoodType::Animal);
        return entity;
    }

    static void AddMovementComponents(RegistryType& registry, Entity entity, const double normalSpeed, const double energyPerMeter) {
        registry.AddComponent(entity, Movement(normalSpeed, energyPerMeter));
        registry.AddComponent(entity, Velocity(normalSpeed));
        registry.AddComponent(entity, Direction::North);
    }

private:
    static constexpr double m_metabolism = 0.5;
    static constexpr double m_movementSpeed = 30;
    static constexpr double m_energyPerMeter = 0.02;
    static constexpr double m_foodDetectionRadius = 125;
    static constexpr double m_eatingRadius = 12;
    static constexpr double m_eatingEnergyPerSecond = 8;
    static constexpr double m_reproductionEnergyThresholdFraction = 0.6;
    static constexpr Time m_reproductionInterval{10};
    static constexpr unsigned m_maxOffspringCount = 1;
    static constexpr double m_offspringEnergyFraction = 0.5;
    static constexpr double m_offspringSpawnRadius = 15;
    static constexpr double m_renderSize = 7;
    static constexpr RenderColor m_renderColor{220, 200, 0};
    static constexpr double m_plantPhotosynthesis = 4;
    static constexpr double m_herbivoreDangerRadius = 100;
    static constexpr double m_herbivoreFleeSpeed = 42;

    static void AddOrganismComponents(RegistryType& registry, Entity entity, const FoodType foodType, const double maxEnergy, const ReproductionMethod reproductionMethod, const RenderShape shape) {
        registry.AddComponent(entity, foodType);
        registry.AddComponent(entity, Metabolism(m_metabolism));
        registry.AddComponent(entity, Reproduction(maxEnergy * m_reproductionEnergyThresholdFraction, m_reproductionInterval, m_maxOffspringCount, maxEnergy * m_offspringEnergyFraction, m_offspringSpawnRadius, reproductionMethod));
        registry.AddComponent(entity, Renderable(shape, m_renderSize, m_renderColor));
    }

    void AddAnimalComponents(RegistryType& registry, Entity entity, const FoodType foodType) {
        AddMovementComponents(registry, entity, m_movementSpeed, m_energyPerMeter);
        registry.AddComponent(entity, Diet({foodType}, m_foodDetectionRadius, m_eatingRadius, m_eatingEnergyPerSecond));
    }

    template <typename Tag>
    static Entity SpawnEntity(RegistryType& registry, const Position& position, const double initialEnergy, const double maxEnergy) {
        const Energy energy(maxEnergy, initialEnergy);
        const Entity entity = registry.CreateEntity();
        registry.AddComponent(entity, Tag{});
        registry.AddComponent(entity, position);
        registry.AddComponent(entity, energy);
        return entity;
    }
};

#endif //OOD_ECS_ENTITYFACTORY_H
