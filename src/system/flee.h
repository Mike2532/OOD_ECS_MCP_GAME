#ifndef OOD_ECS_FLEESYSTEM_H
#define OOD_ECS_FLEESYSTEM_H

#include "../component/flee.h"
#include "../component/movement.h"
#include "../component/velocity.h"
#include "helper/target.h"

class FleeSystem
{
public:
    static void Run(Registry& registry) {
        auto fn = [&registry](const Entity entity, const Flee& flee, const Movement& movement, const Position& position, Direction& direction, Velocity& velocity) {
            if (const auto threat = FindNearestThreat(registry, entity, flee, position)) {
                direction = ChooseDirection(threat.value(), position, direction);
                velocity = Velocity(flee.GetFleeSpeed());
            } else {
                velocity = Velocity(movement.GetNormalSpeed());
            }
        };
        registry.Each<Flee, Movement, Position, Direction, Velocity>(fn);
    }
};


#endif //OOD_ECS_FLEESYSTEM_H
