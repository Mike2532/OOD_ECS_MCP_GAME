#ifndef OOD_ECS_DEATHSYSTEM_H
#define OOD_ECS_DEATHSYSTEM_H

#include <vector>
#include "../component/energy.h"
#include "../registry/registry.h"

class DeathSystem
{
public:
    static void Run(Registry& registry) {
        std::vector<Entity> died;
        registry.Each<Energy>([&died](const Entity entity, const Energy& energy) {
            if (energy.GetCurrentEnergy() <= 0) {
                died.push_back(entity);
            }
        });

        for (const Entity entity : died) {
            registry.RemoveEntity(entity);
        }
    }
};


#endif //OOD_ECS_DEATHSYSTEM_H
