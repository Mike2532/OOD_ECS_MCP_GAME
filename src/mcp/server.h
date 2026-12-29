#ifndef OOD_ECS_SERVER_H
#define OOD_ECS_SERVER_H

#include <mcp/http_server_host.hpp>
#include <mcp/mcp.hpp>
#include <exception>
#include <fstream>
#include <functional>
#include <future>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include "../command/command.h"
#include "../registry/registry.h"
#include "handlers/spawnhandler.h"
#include "handlers/mutationhandler.h"
#include "handlers/simulationhandler.h"
#include "handlers/worldinfohandler.h"

class MCPGuard
{
public:
    using Handler = std::function<std::string(const nlohmann::json&)>;

    MCPGuard(const std::string& host, const int port, const std::string& path, Registry& registry, CommandQueue& commandQueue, const Config& config, World& world)
        : m_commandQueue(commandQueue), m_host(InitMCP(host, port, path, registry, commandQueue, config, world))
    {
        m_host.start();
    }

    ~MCPGuard() {
        m_commandQueue.Close();
        m_host.stop();
    }

private:
    CommandQueue& m_commandQueue;
    mcp::HttpServerHost m_host;
    inline static const std::string m_schemaDirectory = "src/mcp/schemas/";

    static void RegisterCommand(mcp::Server& server, CommandQueue& commandQueue, const std::string& name, const nlohmann::json& schema, std::function<void(const nlohmann::json&)> command, const std::string& description) {
        RegisterAbstract(
            server,
            commandQueue,
            name,
            schema,
            [command](const nlohmann::json& args) {
                command(args);
                return "OK";
            },
            description
        );
    }

    static void RegisterAbstract(mcp::Server& server, CommandQueue& commandQueue, const std::string& name, const nlohmann::json& schema, Handler handler, const std::string& description) {
        server.tool(
            name,
            schema,
            [&commandQueue, handler](const nlohmann::json& args) {
                return Execute(commandQueue, handler, args);
            },
            std::nullopt,
            description
        );
    }

    static mcp::CallToolResult Execute(CommandQueue& commandQueue, Handler handler, const nlohmann::json& args) {
        try {
            auto promise = std::make_shared<std::promise<std::string>>();
            auto future = promise->get_future();
            const bool accepted = commandQueue.Push([handler, args, promise] {
                try {
                    promise->set_value(handler(args));
                } catch (...) {
                    promise->set_exception(std::current_exception());
                }
            });
            if (!accepted) {
                throw std::runtime_error("game is shutting down");
            }
            promise.reset();
            return {.content = {mcp::TextContent{.text = future.get()}}};
        } catch (const std::exception& error) {
            return {.content = {mcp::TextContent{.text = error.what()}}, .is_error = true};
        }
    }

    [[nodiscard]] static mcp::HttpServerHost InitMCP(const std::string& host, const int port, const std::string& path, Registry& registry, CommandQueue& commandQueue, const Config& config, World& world) {
        auto spawnHandler = std::make_shared<SpawnHandler>(registry, config);
        auto worldInfoHandler = std::make_shared<WorldInfoHandler>(world, registry);
        auto simulationHandler = std::make_shared<SimulationHandler>(world);
        auto mutationHandler = std::make_shared<MutationHandler>(registry);
        return {
            mcp::Implementation{
                .name = "ood-ecs-game",
                .version = "1.0.0"
            },
            mcp::HttpServerHost::Options{
                .host = host,
                .port = port,
                .path = path,
            },
            [spawnHandler, worldInfoHandler, simulationHandler, mutationHandler, &commandQueue](mcp::Server& server) {
                RegisterGameTools(server, commandQueue, spawnHandler, worldInfoHandler, simulationHandler, mutationHandler);
            }
        };
    }

    static nlohmann::json LoadSchema(const std::string& fileName) {
        const std::string schemaPath = m_schemaDirectory + fileName;
        std::ifstream schemaFile(schemaPath);
        if (!schemaFile) {
            throw std::runtime_error("Failed to open MCP schema: " + schemaPath);
        }
        return nlohmann::json::parse(schemaFile);
    }

    static void RegisterGameTools(
        mcp::Server& server,
        CommandQueue& commandQueue,
        const std::shared_ptr<SpawnHandler>& spawnHandler,
        const std::shared_ptr<WorldInfoHandler>& worldInfoHandler,
        const std::shared_ptr<SimulationHandler>& simulationHandler,
        const std::shared_ptr<MutationHandler>& mutationHandler
    ) {
        RegisterSpawnRandom(server, commandQueue, spawnHandler);
        RegisterSpawnAt(server, commandQueue, spawnHandler);
        RegisterWorldInfo(server, commandQueue, worldInfoHandler);
        RegisterSetPaused(server, commandQueue, simulationHandler);
        RegisterSetSpeed(server, commandQueue, simulationHandler);
        RegisterStep(server, commandQueue, simulationHandler);
        RegisterListComponents(server, commandQueue, mutationHandler);
        RegisterToggleComponent(server, commandQueue, mutationHandler);
    }

    static void RegisterSpawnRandom(mcp::Server& server, CommandQueue& commandQueue, const std::shared_ptr<SpawnHandler>& spawnHandler) {
        RegisterCommand(
            server,
            commandQueue,
            "SpawnRandom",
            LoadSchema("spawn_random.json"),
            [spawnHandler](const nlohmann::json& args) {
                spawnHandler->SpawnRandom(args);
            },
            "Create organisms at random positions within the world."
        );
    }

    static void RegisterWorldInfo(mcp::Server& server, CommandQueue& commandQueue, const std::shared_ptr<WorldInfoHandler>& handler) {
        RegisterAbstract(
            server,
            commandQueue,
            "GetWorldInfo",
            LoadSchema("world_info.json"),
            [handler](const nlohmann::json& args) {
                return handler->GetWorldInfo(args).dump();
            },
            "Get the simulation state and population statistics shown in the game panel."
        );
    }

    static void RegisterSetPaused(mcp::Server& server, CommandQueue& commandQueue, const std::shared_ptr<SimulationHandler>& handler) {
        RegisterCommand(
            server,
            commandQueue,
            "SetPaused",
            LoadSchema("set_paused.json"),
            [handler](const nlohmann::json& args) {
                handler->SetPaused(args);
            },
            "Pause or resume the simulation."
        );
    }

    static void RegisterSetSpeed(mcp::Server& server, CommandQueue& commandQueue, const std::shared_ptr<SimulationHandler>& handler) {
        RegisterCommand(
            server,
            commandQueue,
            "SetSpeed",
            LoadSchema("set_speed.json"),
            [handler](const nlohmann::json& args) {
                handler->SetSpeed(args);
            },
            "Set simulation speed, clamped to the range 0.25 to 4."
        );
    }

    static void RegisterStep(mcp::Server& server, CommandQueue& commandQueue, const std::shared_ptr<SimulationHandler>& handler) {
        RegisterCommand(
            server,
            commandQueue,
            "Step",
            LoadSchema("step.json"),
            [handler](const nlohmann::json& args) {
                handler->Step(args);
            },
            "Execute one simulation step, including while paused."
        );
    }

    static void RegisterListComponents(mcp::Server& server, CommandQueue& commandQueue, const std::shared_ptr<MutationHandler>& handler) {
        RegisterAbstract(
            server,
            commandQueue,
            "ListComponents",
            LoadSchema("list_components.json"),
            [handler](const nlohmann::json& args) {
                return handler->ListComponents(args).dump();
            },
            "List ECS components and whether they support toggling."
        );
    }

    static void RegisterToggleComponent(mcp::Server& server, CommandQueue& commandQueue, const std::shared_ptr<MutationHandler>& handler) {
        RegisterCommand(
            server,
            commandQueue,
            "ToggleComponent",
            LoadSchema("toggle_component.json"),
            [handler](const nlohmann::json& args) {
                handler->Toggle(args);
            },
            "Toggle a mutation component independently on every organism of the specified type."
        );
    }

    static void RegisterSpawnAt(mcp::Server& server, CommandQueue& commandQueue, const std::shared_ptr<SpawnHandler>& spawnHandler) {
        RegisterCommand(
            server,
            commandQueue,
            "SpawnAt",
            LoadSchema("spawn_at.json"),
            [spawnHandler](const nlohmann::json& args) {
                spawnHandler->SpawnAt(args);
            },
            "Create organisms at the specified world coordinates."
        );
    }

};


#endif // OOD_ECS_SERVER_H
