#ifndef OOD_ECS_CONFIG_H
#define OOD_ECS_CONFIG_H

struct Config
{
    const int worldWidth = 800;
    const int worldHeight = 600;
    const int physicUpdatesPerSecond = 120;
    const int blockSize = 2;
    const double reproductionEnergyThresholdFraction = 0.8;
    const double randomTurnsPerSecond = 0.8;
    const double mutationProbability = 0.1;
    const int randomSeed = 42;
    const double plantDensityRadius = 30;
    const int maxPlantsInRadius = 6;
    const int initialPlantCount = 60;
    const int initialHerbivoreCount = 25;
    const int initialPredatorCount = 15;
    const int simulationPanelWidth = 280;
    const int simulationPanelFontSize = 16;
    const float simulationPanelPadding = 15.f;
};

#endif //OOD_ECS_CONFIG_H
