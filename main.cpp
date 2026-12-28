#include "src/world/world.h"

int main() {
    Registry registry;
    const Config config;
    World world(registry, config);
    world.StartSimulation();
}
