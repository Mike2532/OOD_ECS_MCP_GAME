#ifndef OOD_ECS_TARGET_H
#define OOD_ECS_TARGET_H

#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include "../../component/diet.h"
#include "../../component/direction.h"
#include "../../component/flee.h"
#include "../../component/foodtype.h"
#include "../../component/position.h"
#include "../../registry/registry.h"

inline bool IsHerbivore(Registry& registry, Entity entity) {
    if (!registry.HasComponent<Diet>(entity)) {
        return false;
    }

    const auto& diet = registry.GetComponent<Diet>(entity);
    return diet.CanEat(FoodType::Plant) && !diet.CanEat(FoodType::Animal);
}

inline bool CanEat(Registry& registry, Entity candidate, const Diet& diet) {
    if (!registry.HasComponent<FoodType>(candidate)) {
        return false;
    }
    const auto foodType = registry.GetComponent<FoodType>(candidate);
    return diet.CanEat(foodType) && (foodType != FoodType::Animal || IsHerbivore(registry, candidate));
}

inline double GetDistance(const Position& first, const Position& second) {
    return std::hypot(first.GetX() - second.GetX(), first.GetY() - second.GetY());
}

inline std::optional<Position> FindNearestFood(Registry& registry, Entity entity, const Diet& diet, const Position& position) {
    const auto nearby = registry.FindNearby(position, diet.GetDetectionRadius());
    std::optional<Position> nearestPosition;
    auto nearestDistance = std::numeric_limits<double>::infinity();

    for (const Entity candidate : nearby) {
        if (candidate == entity || !CanEat(registry, candidate, diet)) {
            continue;
        }

        const auto& candidatePosition = registry.GetComponent<Position>(candidate);
        const auto distance = GetDistance(position, candidatePosition);
        if (distance < nearestDistance) {
            nearestDistance = distance;
            nearestPosition = candidatePosition;
        }
    }
    return nearestPosition;
}

inline bool IsThreat(Registry& registry, Entity entity, Entity candidate) {
    if (!registry.HasComponent<Diet>(candidate)) {
        return false;
    }
    return CanEat(registry, entity, registry.GetComponent<Diet>(candidate));
}

inline std::optional<Position> FindNearestThreat(Registry& registry, Entity entity, const Flee& flee, const Position& position) {
    const auto nearby = registry.FindNearby(position, flee.GetDangerRadius());
    std::optional<Position> nearestPosition;
    auto nearestDistance = std::numeric_limits<double>::infinity();

    for (const Entity candidate : nearby) {
        if (candidate == entity || !IsThreat(registry, entity, candidate)) {
            continue;
        }

        const auto& candidatePosition = registry.GetComponent<Position>(candidate);
        const auto distance = GetDistance(position, candidatePosition);
        if (distance < nearestDistance) {
            nearestDistance = distance;
            nearestPosition = candidatePosition;
        }
    }
    return nearestPosition;
}

inline Direction ChooseDirection(const Position& position, const Position& target, const Direction currentDirection) {
    const auto dx = target.GetX() - position.GetX();
    const auto dy = target.GetY() - position.GetY();
    if (dx == 0 && dy == 0) {
        return currentDirection;
    }

    const auto horizontal = dx > 0 ? Direction::East : Direction::West;
    const auto vertical = dy > 0 ? Direction::North : Direction::South;
    if (std::abs(dx) > std::abs(dy)) {
        return horizontal;
    }
    if (std::abs(dy) > std::abs(dx)) {
        return vertical;
    }
    if (currentDirection == horizontal || currentDirection == vertical) {
        return currentDirection;
    }
    return horizontal;
}

inline std::pair<int, int> DirectionToVector(const Direction dir) {
    switch (dir) {
        case Direction::North: return std::make_pair(0, 1);
        case Direction::East: return std::make_pair(1, 0);
        case Direction::South: return std::make_pair(0, -1);
        case Direction::West: return std::make_pair(-1, 0);
        default:
            throw std::invalid_argument("unexpected direction value");
    }
}

#endif //OOD_ECS_TARGET_H
