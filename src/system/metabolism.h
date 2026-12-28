#ifndef OOD_ECS_METABOLISMSYSTEM_H
#define OOD_ECS_METABOLISMSYSTEM_H

#include "../common/config.h"
#include "../common/time.h"
#include "../component/energy.h"
#include "../component/metabolism.h"
#include "../registry/registry.h"

class MetabolismSystem
{
public:
    static void Run(Registry& registry, const Time& dt, const Config&, const double timeMultiplayer = 1) {
        auto timePassed = dt.count() * timeMultiplayer;
        auto fn = [timePassed](Entity, const Metabolism& metabolism, Energy& energy) {
            const auto consumed = metabolism.GetEnergyPerSecond() * timePassed;
            energy.ConsumeEnergy(consumed);
        };
        registry.Each<Metabolism, Energy>(fn);
    }
};


#endif //OOD_ECS_METABOLISMSYSTEM_H
