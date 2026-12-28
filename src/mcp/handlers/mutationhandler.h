#ifndef OOD_ECS_MUTATION_HANDLER_H
#define OOD_ECS_MUTATION_HANDLER_H

#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include "../../registry/registry.h"
#include "../../system/helper/mutation.h"

class MutationHandler
{
public:
    explicit MutationHandler(Registry& registry)
        : m_registry(registry), m_generator(std::random_device{}())
    {
    }

    nlohmann::json Toggle(const nlohmann::json& args) {
        if (!args.is_object() || args.size() != 2 || !args.contains("type") || !args.contains("component")) {
            throw std::invalid_argument("expected type and component");
        }
        const auto type = args.at("type").get<std::string>();
        const auto componentName = args.at("component").get<std::string>();
        const auto component = ParseComponent(componentName);
        const auto count = ApplyForType(type, [&](const Entity entity) {
            ToggleMutationComponent(m_registry, entity, component, m_generator);
            return true;
        });
        return {{"type", type}, {"component", componentName}, {"count", count}};
    }

    nlohmann::json Multiply(const nlohmann::json& args) {
        const auto [component, factor] = ParseMultiplyArgs(args, true);
        const auto type = args.at("type").get<std::string>();
        const auto count = ApplyForType(type, [&](const Entity entity) {
            if (!HasNumericMutationComponent(m_registry, entity, component)) {
                return false;
            }
            MultiplyMutationComponent(m_registry, entity, component, factor);
            return true;
        });
        return {{"type", type}, {"component", args.at("component")}, {"factor", factor}, {"count", count}};
    }

    nlohmann::json MultiplyForAll(const nlohmann::json& args) {
        const auto [component, factor] = ParseMultiplyArgs(args, false);
        const auto count = MultiplyOwners(component, factor);
        return {{"component", args.at("component")}, {"factor", factor}, {"count", count}};
    }

    nlohmann::json ListComponents(const nlohmann::json& args) const {
        if (!args.is_object() || !args.empty()) {
            throw std::invalid_argument("expected an empty object");
        }
        auto components = nlohmann::json::array();
        for (const auto& [name, component] : m_mutableComponents) {
            components.push_back({{"name", name}, {"toggleSupported", true}, {"multiplySupported", SupportsMultiply(component)}});
        }
        for (const auto* name : m_otherComponents) {
            components.push_back({{"name", name}, {"toggleSupported", false}, {"multiplySupported", false}});
        }
        return {{"components", components}};
    }

private:
    static constexpr std::array m_mutableComponents{
        std::pair{"Photosynthesis", MutationComponent::Photosynthesis},
        std::pair{"Diet", MutationComponent::Diet},
        std::pair{"Flee", MutationComponent::Flee},
        std::pair{"Movement", MutationComponent::Movement},
        std::pair{"Metabolism", MutationComponent::Metabolism},
        std::pair{"FoodType", MutationComponent::FoodType},
        std::pair{"Reproduction", MutationComponent::Reproduction},
        std::pair{"Toxicity", MutationComponent::Toxicity},
        std::pair{"ToxicityResistance", MutationComponent::ToxicityResistance}
    };
    static constexpr std::array m_otherComponents{"Position", "Energy", "Velocity", "Direction", "Renderable", "PlantTag", "HerbivoreTag", "PredatorTag"};
    Registry& m_registry;
    std::mt19937 m_generator;

    static MutationComponent ParseComponent(const std::string& name) {
        for (const auto& [componentName, component] : m_mutableComponents) {
            if (name == componentName) {
                return component;
            }
        }
        throw std::invalid_argument("unknown mutable component: " + name);
    }

    static std::pair<MutationComponent, double> ParseMultiplyArgs(const nlohmann::json& args, const bool withType) {
        const std::size_t requiredCount = withType ? 2 : 1;
        const auto expectedCount = args.contains("factor") ? requiredCount + 1 : requiredCount;
        if (!args.is_object() || !args.contains("component") || args.contains("type") != withType ||
            args.size() != expectedCount) {
            throw std::invalid_argument("invalid multiplication arguments");
        }
        const auto component = ParseComponent(args.at("component").get<std::string>());
        if (!SupportsMultiply(component)) {
            throw std::invalid_argument("component does not support multiplication");
        }
        if (args.contains("factor") && !args.at("factor").is_number()) {
            throw std::invalid_argument("factor must be a number");
        }
        const auto factor = args.value("factor", 1.5);
        if (!std::isfinite(factor) || factor <= 0) {
            throw std::invalid_argument("factor must be positive and finite");
        }
        return {component, factor};
    }

    std::size_t MultiplyOwners(const MutationComponent component, const double factor) {
        switch (component) {
            case MutationComponent::Photosynthesis:
                return MultiplyOwners<Photosynthesis>(component, factor);
            case MutationComponent::Diet:
                return MultiplyOwners<Diet>(component, factor);
            case MutationComponent::Flee:
                return MultiplyOwners<Flee>(component, factor);
            case MutationComponent::Movement:
                return MultiplyOwners<Movement>(component, factor);
            case MutationComponent::Metabolism:
                return MultiplyOwners<Metabolism>(component, factor);
            case MutationComponent::Reproduction:
                return MultiplyOwners<Reproduction>(component, factor);
            default:
                throw std::invalid_argument("component does not support multiplication");
        }
    }

    template <typename Component>
    std::size_t MultiplyOwners(const MutationComponent component, const double factor) {
        std::size_t count = 0;
        m_registry.Each<Component>([&](const Entity entity, const Component&) {
            MultiplyMutationComponent(m_registry, entity, component, factor);
            ++count;
        });
        return count;
    }

    static bool SupportsMultiply(const MutationComponent component) {
        return std::ranges::find(numericMutationComponents, component) != numericMutationComponents.end();
    }

    template <typename Action>
    std::size_t ApplyForType(const std::string& type, const Action& action) {
        if (type == "plant") {
            return ApplyForTag<PlantTag>(action);
        }
        if (type == "herbivore") {
            return ApplyForTag<HerbivoreTag>(action);
        }
        if (type == "predator") {
            return ApplyForTag<PredatorTag>(action);
        }
        throw std::invalid_argument("type must be plant, herbivore, or predator");
    }

    template <typename Tag, typename Action>
    std::size_t ApplyForTag(const Action& action) {
        std::size_t count = 0;
        m_registry.Each<Tag>([&](const Entity entity, const Tag&) {
            if (action(entity)) {
                ++count;
            }
        });
        return count;
    }
};

#endif // OOD_ECS_MUTATION_HANDLER_H
