#ifndef OOD_ECS_RENDER_SYSTEM_H
#define OOD_ECS_RENDER_SYSTEM_H

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <stdexcept>
#include <string>
#include "../common/config.h"
#include "../common/time.h"
#include "../component/diet.h"
#include "../component/direction.h"
#include "../component/energy.h"
#include "../component/movement.h"
#include "../component/photosynthesis.h"
#include "../component/position.h"
#include "../component/renderable.h"
#include "../registry/registry.h"
#include "helper/target.h"
#include "simulationstatistics.h"

enum class OrganismTemplate{Plant, Herbivore, Predator};

struct SimulationDisplay
{
    Time elapsedTime{0};
    bool paused = false;
    double speed = 1;
    OrganismTemplate selectedTemplate = OrganismTemplate::Plant;
};

class RenderSystem
{
public:
    void Run(Registry& registry, sf::RenderWindow& window, const Config& config, const SimulationDisplay& display, const sf::Font& font) {
        window.clear(sf::Color::White);
        DrawWorld(registry, window, config);
        DrawPanelInViewport(registry, window, config, display, font);
        window.display();
    }

private:
    const std::array<std::string, 9> m_panelText{
        "Controls\n",
        "Cmd + / -: Zoom\n",
        "Cmd + arrows: Move camera\n",
        "Space: Pause / resume\n",
        "N: Single step (paused)\n",
        "+ / -: Change speed\n",
        "R: Restart world\n",
        "1 / 2 / 3: Select organism\n",
        "Left click: Place organism"
    };

    static void DrawWorld(Registry& registry, sf::RenderWindow& window, const Config& config) {
        registry.Each<Renderable, Position, Energy>([&](Entity entity, const Renderable& renderable,
            const Position& position, const Energy& energy) {
            DrawRenderableEntity(registry, entity, window, position, renderable, energy, config);
        });
        DrawWorldBorder(window, config);
    }

    void DrawPanelInViewport(Registry& registry, sf::RenderWindow& window, const Config& config, const SimulationDisplay& display, const sf::Font& font) {
        const auto windowSize = window.getSize();
        const auto panelWidth = std::min(static_cast<float>(config.simulationPanelWidth), static_cast<float>(windowSize.x));
        if (panelWidth <= 0 || windowSize.y == 0) {
            return;
        }

        const auto worldView = window.getView();
        const sf::Vector2f panelPosition(static_cast<float>(config.worldWidth), 0.f);
        const sf::Vector2f panelSize(panelWidth, static_cast<float>(windowSize.y));
        const auto viewportWidth = panelWidth / static_cast<float>(windowSize.x);
        const sf::Vector2f viewportPosition(1.f - viewportWidth, 0.f);
        const sf::Vector2f viewportSize(viewportWidth, 1.f);
        sf::View panelView(sf::FloatRect(panelPosition, panelSize));
        panelView.setViewport(sf::FloatRect(viewportPosition, viewportSize));
        window.setView(panelView);
        DrawSimulationPanel(registry, window, config, display, font);
        window.setView(worldView);
    }

    static std::size_t GetRenderPointCount(const RenderShape shape) {
        switch (shape) {
            case RenderShape::Triangle: return 3;
            case RenderShape::Square: return 4;
            default:
                return 30;
        }
    }

    static sf::Color GetEntityRenderColor(Registry& registry, const Entity entity) {
        if (registry.HasComponent<Diet>(entity)) {
            const auto& diet = registry.GetComponent<Diet>(entity);
            if (diet.CanEat(FoodType::Animal)) {
                return sf::Color::Red;
            }
            if (diet.CanEat(FoodType::Plant)) {
                return sf::Color::Yellow;
            }
        }
        if (registry.HasComponent<Photosynthesis>(entity)) {
            return sf::Color::Green;
        }

        return sf::Color::Black;
    }

    static void DrawMovementMark(Registry& registry, Entity entity, sf::RenderWindow& window, const sf::Vector2f& center, const float radius) {
        if (!registry.HasComponent<Movement>(entity) || !registry.HasComponent<Direction>(entity)) {
            return;
        }

        const auto direction = registry.GetComponent<Direction>(entity);
        const auto [x, y] = DirectionToVector(direction);
        sf::VertexArray tail(sf::PrimitiveType::Lines, 2);
        tail[0].position = center;
        tail[1].position = center + sf::Vector2f(static_cast<float>(x), static_cast<float>(-y)) * (radius * 2.0f);
        tail[0].color = sf::Color::Black;
        tail[1].color = sf::Color::Black;
        window.draw(tail);
    }

    static double GetEnergyFraction(const Energy& energy) {
        if (energy.GetMaxEnergy() <= 0) {
            return 0;
        }
        return std::clamp(energy.GetCurrentEnergy() / energy.GetMaxEnergy(), 0.0, 1.0);
    }

    static void DrawEnergyBar(sf::RenderWindow& window, const sf::Vector2f& center, const float radius, const Energy& energy, const Config& config) {
        const float worldWidth = static_cast<float>(config.worldWidth);
        const float width = std::min(std::max(radius * 2.0f, 16.0f), worldWidth);
        const sf::Vector2f position(std::clamp(center.x - width / 2.0f, 0.0f, worldWidth - width), std::max(center.y - radius - 7.0f, 1.0f));

        sf::RectangleShape background({width, 4.0f});
        background.setPosition(position);
        background.setFillColor(sf::Color::Black);
        background.setOutlineColor(sf::Color::Black);
        background.setOutlineThickness(1.0f);
        window.draw(background);

        sf::RectangleShape fill({width * static_cast<float>(GetEnergyFraction(energy)), 4.0f});
        fill.setPosition(position);
        fill.setFillColor(sf::Color::Green);
        window.draw(fill);
    }

    static void DrawRenderableEntity(Registry& registry, Entity entity, sf::RenderWindow& window, const Position& position, const Renderable& renderable, const Energy& energy, const Config& config) {
        const auto size = static_cast<float>(renderable.GetSize());
        const sf::Vector2f center(static_cast<float>(position.GetX()), static_cast<float>(config.worldHeight) - static_cast<float>(position.GetY()));

        DrawMovementMark(registry, entity, window, center, size);

        sf::CircleShape shape(size, GetRenderPointCount(renderable.GetShape()));
        shape.setOrigin({size, size});
        shape.setPosition(center);
        shape.setFillColor(GetEntityRenderColor(registry, entity));
        if (registry.HasComponent<Photosynthesis>(entity)) {
            shape.setOutlineColor(sf::Color::Green);
            shape.setOutlineThickness(1.0f);
        }
        window.draw(shape);
        DrawEnergyBar(window, center, size, energy, config);
    }

    static std::string GetOrganismTemplateName(const OrganismTemplate organismTemplate) {
        switch (organismTemplate) {
            case OrganismTemplate::Plant: return "Plant";
            case OrganismTemplate::Herbivore: return "Herbivore";
            case OrganismTemplate::Predator: return "Predator";
            default:
                throw std::runtime_error("Unknown OrganismTemplate");
        }
    }

    std::string GetSimulationPanelText(const SimulationDisplay& display, const SimulationStatistics& statistics) const {
        std::string text = "Simulation\n";
        text += display.paused ? "Paused\n" : "Running\n";
        text += "Time: " + std::to_string(display.elapsedTime.count()) + " s\n";
        text += "Speed: " + std::to_string(display.speed) + "x\n\n";
        text += "Population\n";
        text += "Alive: " + std::to_string(statistics.alive) + "\n";
        text += "Photosynthesis: " + std::to_string(statistics.photosynthesis) + "\n";
        text += "Plant diet: " + std::to_string(statistics.plantDiet) + "\n";
        text += "Animal diet: " + std::to_string(statistics.animalDiet) + "\n";
        text += "Movement: " + std::to_string(statistics.movement) + "\n\n";
        text += "Selected: " + GetOrganismTemplateName(display.selectedTemplate) + "\n\n";
        for (const auto& line : m_panelText) {
            text += line;
        }
        return text;
    }

    void DrawSimulationPanel(Registry& registry, sf::RenderWindow& window, const Config& config, const SimulationDisplay& display, const sf::Font& font) const {
        const float panelX = static_cast<float>(config.worldWidth);
        sf::RectangleShape background({static_cast<float>(config.simulationPanelWidth), static_cast<float>(window.getSize().y)});
        background.setPosition({panelX, 0.0f});
        background.setFillColor(sf::Color::White);
        background.setOutlineColor(sf::Color::Black);
        background.setOutlineThickness(1.0f);
        window.draw(background);

        sf::Text text(font, GetSimulationPanelText(display, SimulationStatisticsSystem{}.Run(registry)), static_cast<unsigned>(config.simulationPanelFontSize));
        text.setPosition({panelX + config.simulationPanelPadding, config.simulationPanelPadding});
        text.setFillColor(sf::Color::Black);
        window.draw(text);
    }

    static void DrawWorldBorder(sf::RenderWindow& window, const Config& config) {
        sf::RectangleShape border({static_cast<float>(config.worldWidth), static_cast<float>(config.worldHeight)});
        border.setFillColor(sf::Color::Transparent);
        border.setOutlineColor(sf::Color::Black);
        border.setOutlineThickness(-2.f);
        window.draw(border);
    }
};


#endif //OOD_ECS_RENDER_SYSTEM_H
