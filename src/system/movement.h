#ifndef OOD_ECS_SYSTEM_H
#define OOD_ECS_SYSTEM_H

#include <algorithm>
#include <cmath>
#include <memory>
#include <random>
#include <stdexcept>
#include "../common/config.h"
#include "../common/random.h"
#include "../common/time.h"
#include "../component/direction.h"
#include "../component/velocity.h"
#include "../component/position.h"
#include "../registry/registry.h"
#include "helper/target.h"

class MovementSystem
{
public:
    static void Run(Registry& registry, const Time& dt, const Config& config, const std::shared_ptr<std::mt19937>& generator, const double timeMultiplayer = 1) {
        if (!generator) {
            throw std::invalid_argument("Random generator must not be null");
        }
        RunWithGenerator(registry, dt, config, *generator, timeMultiplayer);
    }

private:
    static Position CalculateDestination(const Position& position, const Direction direction, const double distance, const Config& config) {
        const auto [dirX, dirY] = DirectionToVector(direction);
        const auto x = std::clamp(position.GetX() + distance * dirX, 0.0, static_cast<double>(config.worldWidth));
        const auto y = std::clamp(position.GetY() + distance * dirY, 0.0, static_cast<double>(config.worldHeight));
        return Position(x, y);
    }

    static double GetMovementEnergyCost(Registry& registry, const Entity entity) {
        if (!registry.HasComponent<Movement>(entity) || !registry.HasComponent<Energy>(entity)) {
            return 0;
        }
        return registry.GetComponent<Movement>(entity).GetEnergyPerMeter();
    }

    static void MoveEntity(Registry& registry, const Entity entity, const Position& position, const Direction direction, const double requestedDistance, const Config& config) {
        const auto energyCost = GetMovementEnergyCost(registry, entity);
        const auto distance = energyCost > 0
            ? std::min(requestedDistance, registry.GetComponent<Energy>(entity).GetCurrentEnergy() / energyCost)
            : requestedDistance;
        const auto destination = CalculateDestination(position, direction, distance, config);
        const auto traveled = std::hypot(destination.GetX() - position.GetX(), destination.GetY() - position.GetY());

        registry.AddComponent(entity, destination);
        if (energyCost > 0) {
            registry.GetComponent<Energy>(entity).ConsumeEnergy(traveled * energyCost);
        }
    }

    static Direction RandomDirection(const Direction current, std::mt19937& generator) {
        return static_cast<Direction>((static_cast<int>(current) + 1 + generator() % 3) % 4);
    }

    static void RunWithGenerator(Registry& registry, const Time& dt, const Config& config, std::mt19937& generator, const double timeMultiplayer = 1) {
        const auto timePassed = dt.count() * timeMultiplayer;
        const auto probability = config.randomTurnsPerSecond * timePassed;
        auto fn = [&](const Entity entity, const Velocity& velocity, Direction& direction, const Position& position) {
            MoveEntity(registry, entity, position, direction, velocity.GetVelocity() * timePassed, config);
            if (velocity.GetVelocity() > 0 && RandomUnit(generator) < probability) {
                direction = RandomDirection(direction, generator);
            }
        };
        registry.Each<Velocity, Direction, Position>(fn);
    }
};



#endif //OOD_ECS_SYSTEM_H
