#include "src/mcp/server.h"
#include "src/world/world.h"

int main() {
    CommandQueue сommandQueue{};
    Registry registry;
    const Config config;
    World world(registry, config, сommandQueue);
    MCPGuard mcp{config.mcpHost, config.mcpPort, config.mcpPath, registry, сommandQueue, config, world};
    world.StartSimulation();
}
