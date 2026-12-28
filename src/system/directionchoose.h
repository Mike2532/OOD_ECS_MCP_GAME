#ifndef OOD_ECS_DIRECTIONCHOOSE_H
#define OOD_ECS_DIRECTIONCHOOSE_H

#include "helper/target.h"

class DirectionChooseSystem
{
public:
    static void Run(Registry& registry) {
        auto fn = [&registry](const Entity entity, const Diet& diet, const Position& position, Direction& direction) {
            if (const auto target = FindNearestFood(registry, entity, diet, position)) {
                direction = ChooseDirection(position, target.value(), direction);
            }
        };
        registry.Each<Diet, Position, Direction>(fn);
    }
};


#endif //OOD_ECS_DIRECTIONCHOOSE_H
