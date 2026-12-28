#ifndef OOD_ECS_MUTATION_HANDLER_H
#define OOD_ECS_MUTATION_HANDLER_H

#include <nlohmann/json.hpp>
#include <array>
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
        std::size_t count = 0;
        if (type == "plant") {
            count = ToggleForTag<PlantTag>(component);
        } else if (type == "herbivore") {
            count = ToggleForTag<HerbivoreTag>(component);
        } else if (type == "predator") {
            count = ToggleForTag<PredatorTag>(component);
        } else {
            throw std::invalid_argument("type must be plant, herbivore, or predator");
        }
        return {{"type", type}, {"component", componentName}, {"count", count}};
    }

    nlohmann::json ListComponents(const nlohmann::json& args) const {
        if (!args.is_object() || !args.empty()) {
            throw std::invalid_argument("expected an empty object");
        }
        auto components = nlohmann::json::array();
        for (const auto& [name, component] : m_mutableComponents) {
            components.push_back({{"name", name}, {"toggleSupported", true}});
        }
        for (const auto* name : m_otherComponents) {
            components.push_back({{"name", name}, {"toggleSupported", false}});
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

    template <typename Tag>
    std::size_t ToggleForTag(const MutationComponent component) {
        std::size_t count = 0;
        m_registry.Each<Tag>([&](const Entity entity, const Tag&) {
            ToggleMutationComponent(m_registry, entity, component, m_generator);
            ++count;
        });
        return count;
    }
};

#endif // OOD_ECS_MUTATION_HANDLER_H
