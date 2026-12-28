#ifndef OOD_ECS_SIMULATION_HANDLER_H
#define OOD_ECS_SIMULATION_HANDLER_H

#include <cmath>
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

    nlohmann::json SetPaused(const nlohmann::json& args) const {
        ValidateArgument(args, "paused");
        if (!args.at("paused").is_boolean()) {
            throw std::invalid_argument("paused must be a boolean");
        }
        m_world.SetPaused(args.at("paused").get<bool>());
        return {{"paused", m_world.GetDisplay().paused}};
    }

    nlohmann::json SetSpeed(const nlohmann::json& args) const {
        ValidateArgument(args, "speed");
        if (!args.at("speed").is_number()) {
            throw std::invalid_argument("speed must be a number");
        }
        const auto speed = args.at("speed").get<double>();
        if (!std::isfinite(speed)) {
            throw std::invalid_argument("speed must be finite");
        }
        m_world.SetSpeed(speed);
        return {{"speed", m_world.GetDisplay().speed}};
    }

    nlohmann::json Step(const nlohmann::json& args) const {
        if (!args.is_object() || !args.empty()) {
            throw std::invalid_argument("Step takes no arguments");
        }
        m_world.Step();
        return {{"elapsedTime", m_world.GetElapsedTime().count()}};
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
