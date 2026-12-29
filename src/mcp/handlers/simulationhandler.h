#ifndef OOD_ECS_SIMULATION_HANDLER_H
#define OOD_ECS_SIMULATION_HANDLER_H

#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include "../../world/world.h"

class SimulationHandler
{
public:
    explicit SimulationHandler(World& world)
        : m_world(world)
    {
    }

    void SetPaused(const nlohmann::json& args) const {
        ValidateArgument(args, "paused");
        if (!args.at("paused").is_boolean()) {
            throw std::invalid_argument("paused must be a boolean");
        }
        m_world.SetPaused(args.at("paused").get<bool>());
    }

    void SetSpeed(const nlohmann::json& args) const {
        ValidateArgument(args, "speed");
        if (!args.at("speed").is_number()) {
            throw std::invalid_argument("speed must be a number");
        }
        const auto speed = args.at("speed").get<double>();
        m_world.SetSpeed(speed);
    }

    void Step(const nlohmann::json& args) const {
        if (!args.is_object() || !args.empty()) {
            throw std::invalid_argument("Step takes no arguments");
        }
        m_world.Step();
    }

private:
    World& m_world;

    static void ValidateArgument(const nlohmann::json& args, const char* name) {
        if (!args.is_object() || args.size() != 1 || !args.contains(name)) {
            throw std::invalid_argument(std::string("expected only ") + name);
        }
    }
};

#endif // OOD_ECS_SIMULATION_HANDLER_H
