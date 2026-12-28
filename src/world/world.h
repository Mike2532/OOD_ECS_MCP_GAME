#ifndef OOD_ECS_WORLD_H
#define OOD_ECS_WORLD_H

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <random>
#include <stdexcept>
#include "../common/config.h"
#include "../common/random.h"
#include "../common/time.h"
#include "../registry/registry.h"
#include "../system/death.h"
#include "../system/directionchoose.h"
#include "../system/feeding.h"
#include "../system/flee.h"
#include "../system/metabolism.h"
#include "../system/movement.h"
#include "../system/photosynthesis.h"
#include "../system/render.h"
#include "../system/reproduction.h"

class World
{
public:
    World(Registry& registry, const Config& config)
        : m_registry(registry),
        m_config(config),
        m_generator(std::make_shared<std::mt19937>(static_cast<std::mt19937::result_type>(config.randomSeed)))
    {
        if (m_config.worldWidth <= 0 || m_config.worldHeight <= 0) {
            throw std::invalid_argument("World dimensions must be positive");
        }
        m_registry.ConfigureGrid(m_config.blockSize);
    }

    void StartSimulation() {
        Reset();
        m_zoomStep = 0;
        const auto width = static_cast<unsigned>(m_config.worldWidth) + static_cast<unsigned>(m_config.simulationPanelWidth);
        const auto height = static_cast<unsigned>(m_config.worldHeight);
        sf::RenderWindow window(sf::VideoMode({width, height}), "OOD ECS");
        sf::View view(sf::FloatRect({0.f, 0.f}, {static_cast<float>(m_config.worldWidth), static_cast<float>(height)}));
        SetWorldViewport(window, view);
        window.setView(view);
        window.setFramerateLimit(60);

        const sf::Font font("/System/Library/Fonts/Supplemental/Arial.ttf");
        auto previousTime = std::chrono::steady_clock::now();

        while (window.isOpen()) {
            const auto currentTime = std::chrono::steady_clock::now();
            Advance(currentTime - previousTime);
            previousTime = currentTime;

            ProcessEvents(window);
            if (!window.isOpen()) {
                break;
            }

            RenderSystem{}.Run(m_registry, window, m_config, m_display, font);
        }
    }

    void Reset() {
        m_registry.Clear();
        m_registry.ConfigureGrid(m_config.blockSize);
        m_generator->seed(static_cast<std::mt19937::result_type>(m_config.randomSeed));
        m_tickCount = 0;
        m_accumulatedTicks = 0;
        m_display.elapsedTime = Time{0};
        SpawnInitialPopulation();
    }

    void Step() {
        if (m_tickCount == 0) {
            const auto start = std::chrono::steady_clock::now();
            Update();
            const auto elapsed = std::chrono::steady_clock::now() - start;
            std::cout << "First physics step: " << elapsed.count() << " ms" << std::endl;
        } else {
            Update();
        }
        ++m_tickCount;
        m_display.elapsedTime = Time{static_cast<double>(m_tickCount) / m_config.physicUpdatesPerSecond};
    }

    void Advance(const Time& realElapsed) {
        if (realElapsed.count() < 0) {
            throw std::invalid_argument("Elapsed time must be non-negative");
        }
        if (m_display.paused) {
            return;
        }

        m_accumulatedTicks += realElapsed.count() * m_display.speed * m_config.physicUpdatesPerSecond;
        while (m_accumulatedTicks >= 1.0) {
            Step();
            m_accumulatedTicks -= 1.0;
        }
    }

    void SetPaused(const bool paused) {
        m_display.paused = paused;
    }

    void SetSpeed(const double speed) {
        m_display.speed = std::clamp(speed, 0.25, 4.0);
    }

    Time GetElapsedTime() const {
        return m_display.elapsedTime;
    }

    bool SpawnAt(const Position& position, const OrganismTemplate organismTemplate) const {
        if (!(position.GetX() >= 0 && position.GetX() <= m_config.worldWidth && position.GetY() >= 0 && position.GetY() <= m_config.worldHeight)) {
            return false;
        }

        switch (organismTemplate) {
            case OrganismTemplate::Plant:
                m_registry.SpawnPlant(position);
                return true;
            case OrganismTemplate::Herbivore:
                m_registry.SpawnHerbivore(position);
                return true;
            case OrganismTemplate::Predator:
                m_registry.SpawnPredator(position);
                return true;
        }
        return false;
    }

private:
    Registry& m_registry;
    const Config m_config;
    const Time m_timeStep{CalculateTimeStep(m_config)};
    std::shared_ptr<std::mt19937> m_generator;
    SimulationDisplay m_display;
    std::uint64_t m_tickCount = 0;
    double m_accumulatedTicks = 0;
    int m_zoomStep = 0;

    static Time CalculateTimeStep(const Config& config) {
        if (config.physicUpdatesPerSecond <= 0) {
            throw std::invalid_argument("Physics updates per second must be positive");
        }
        return Time{1.0 / config.physicUpdatesPerSecond};
    }

    void ProcessEvents(sf::RenderWindow& window) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                return;
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                ProcessKey(window, *key);
            }
            if (event->is<sf::Event::Resized>()) {
                auto view = window.getView();
                SetWorldViewport(window, view);
                window.setView(view);
            }
            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouse->button == sf::Mouse::Button::Left && window.getViewport(window.getView()).contains(mouse->position)) {
                    const auto point = window.mapPixelToCoords(mouse->position);
                    if (point.x >= 0 && point.x < m_config.worldWidth && point.y >= 0 && point.y < m_config.worldHeight) {
                        SpawnAt(Position(point.x, m_config.worldHeight - point.y), m_display.selectedTemplate);
                    }
                }
            }
        }
    }

    void ProcessKey(sf::RenderWindow& window, const sf::Event::KeyPressed& key) {
        if (key.system) {
            MoveCamera(window, key.code);
            return;
        }

        switch (key.code) {
            case sf::Keyboard::Key::Space:
                SetPaused(!m_display.paused);
                break;
            case sf::Keyboard::Key::N:
                Step();
                break;
            case sf::Keyboard::Key::Equal:
                SetSpeed(m_display.speed * 2);
                break;
            case sf::Keyboard::Key::Hyphen:
                SetSpeed(m_display.speed / 2);
                break;
            case sf::Keyboard::Key::R:
                Reset();
                break;
            case sf::Keyboard::Key::Num1:
                m_display.selectedTemplate = OrganismTemplate::Plant;
                break;
            case sf::Keyboard::Key::Num2:
                m_display.selectedTemplate = OrganismTemplate::Herbivore;
                break;
            case sf::Keyboard::Key::Num3:
                m_display.selectedTemplate = OrganismTemplate::Predator;
                break;
            default:
                break;
        }
    }

    void SetWorldViewport(const sf::RenderWindow& window, sf::View& view) const {
        const auto width = static_cast<float>(window.getSize().x);
        const auto worldWidth = std::max(0.f, width - static_cast<float>(m_config.simulationPanelWidth));
        view.setViewport(sf::FloatRect({0.f, 0.f}, {width > 0 ? worldWidth / width : 0.f, 1.f}));
    }

    void MoveCamera(sf::RenderWindow& window, const sf::Keyboard::Key key) {
        auto view = window.getView();
        const auto step = view.getSize() * 0.1f;
        switch (key) {
            case sf::Keyboard::Key::Equal:
                if (m_zoomStep < 10) {
                    view.zoom(0.9f);
                    ++m_zoomStep;
                }
                break;
            case sf::Keyboard::Key::Hyphen:
                if (m_zoomStep > -10) {
                    view.zoom(1.0f / 0.9f);
                    --m_zoomStep;
                }
                break;
            case sf::Keyboard::Key::Left:
                view.move({-step.x, 0.f});
                break;
            case sf::Keyboard::Key::Right:
                view.move({step.x, 0.f});
                break;
            case sf::Keyboard::Key::Up:
                view.move({0.f, -step.y});
                break;
            case sf::Keyboard::Key::Down:
                view.move({0.f, step.y});
                break;
            default:
                return;
        }
        window.setView(view);
    }

    void Update() {
        MetabolismSystem{}.Run(m_registry, m_timeStep, m_config);
        PhotosynthesisSystem{}.Run(m_registry, m_timeStep, m_config);
        DeathSystem{}.Run(m_registry);
        DirectionChooseSystem{}.Run(m_registry);
        FleeSystem{}.Run(m_registry);
        MovementSystem{}.Run(m_registry, m_timeStep, m_config, m_generator);
        FeedingSystem{}.Run(m_registry, m_timeStep);
        DeathSystem{}.Run(m_registry);
        ReproductionSystem{}.Run(m_registry, m_timeStep, m_config, m_generator);
    }

    Position RandomPosition() {
        const auto positionX = RandomUnit(*m_generator) * m_config.worldWidth;
        const auto positionY = RandomUnit(*m_generator) * m_config.worldHeight;
        return Position(positionX, positionY);
    }

    void SpawnInitialPopulation() {
        for (int i = 0; i < m_config.initialPlantCount; ++i) {
            m_registry.SpawnPlant(RandomPosition());
        }
        for (int i = 0; i < m_config.initialHerbivoreCount; ++i) {
            m_registry.SpawnHerbivore(RandomPosition());
        }
        for (int i = 0; i < m_config.initialPredatorCount; ++i) {
            m_registry.SpawnPredator(RandomPosition());
        }
    }

};

#endif //OOD_ECS_WORLD_H
