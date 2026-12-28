#ifndef OOD_ECS_PHOTOSYNTHESISSYSTEM_H
#define OOD_ECS_PHOTOSYNTHESISSYSTEM_H

#include "../common/config.h"
#include "../common/time.h"
#include "../component/energy.h"
#include "../component/photosynthesis.h"
#include "../registry/registry.h"

class PhotosynthesisSystem
{
public:
    static void Run(Registry& registry, const Time& dt, const Config& config, const double timeMultiplayer = 1) {
        auto timePassed = dt.count() * timeMultiplayer;
        auto fn = [timePassed](Entity, const Photosynthesis& photosynthesis, Energy& energy) {
            const auto produced = photosynthesis.GetEnergyPerSecond() * timePassed;
            energy.AddEnergy(produced);
        };
        registry.Each<Photosynthesis, Energy>(fn);
    }
};


#endif //OOD_ECS_PHOTOSYNTHESISSYSTEM_H