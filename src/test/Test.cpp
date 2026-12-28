#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <chrono>
#include <future>
#include <memory>
#include <random>
#include <thread>
#include <vector>
#include "../mcp/handlers/mutationhandler.h"
#include "../mcp/handlers/spawnhandler.h"
#include "../mcp/server.h"
#include "../system/simulationstatistics.h"
#include "../world/world.h"

std::vector<Entity> GetOrganisms(Registry& registry) {
    std::vector<Entity> entities;
    registry.Each<Energy>([&](const Entity entity, const Energy&) {
        entities.push_back(entity);
    });
    std::ranges::sort(entities);
    return entities;
}

class SpawnTestHelper
{
public:
    static std::optional<CommandQueue::Command> TakeCommand(CommandQueue& commands) {
        std::optional<CommandQueue::Command> command;
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        while (!(command = commands.Get()) && std::chrono::steady_clock::now() < deadline) {
            std::this_thread::yield();
        }
        if (!command) {
            commands.Close();
        }
        return command;
    }
};

TEST_CASE("Spawn requests create requested organisms on the game thread") {
    Registry registry;
    CommandQueue commands;
    const Config config;
    const SpawnHandler spawnHandler(registry, config);

    for (const auto& type : {"plant", "herbivore", "predator"}) {
        const nlohmann::json args = {
            {"type", type}, {"count", 2},
            {"coordinates", {{{"x", 10}, {"y", 20}}, {{"x", 30}, {"y", 40}}}}
        };
        auto result = std::async(std::launch::async, [&commands, &spawnHandler, args] {
            return MCPGuard::Execute(commands, [&spawnHandler](const nlohmann::json& input) {
                return spawnHandler.SpawnAt(input);
            }, args);
        });
        auto command = SpawnTestHelper::TakeCommand(commands);
        REQUIRE(command.has_value());
        (*command)();
        const auto response = result.get();
        REQUIRE_FALSE(response.is_error.value_or(false));
        const auto output = nlohmann::json::parse(std::get<mcp::TextContent>(response.content.at(0)).text);
        REQUIRE(output.at("count") == 2);
        for (const auto& item : output.at("entities")) {
            const Entity entity = item.at("id").get<Entity>();
            REQUIRE(registry.HasComponent<Position>(entity));
            REQUIRE(registry.GetComponent<Position>(entity).GetX() == item.at("x").get<double>());
            REQUIRE(registry.GetComponent<Position>(entity).GetY() == item.at("y").get<double>());
            REQUIRE(registry.HasComponent<PlantTag>(entity) == (std::string(type) == "plant"));
            REQUIRE(registry.HasComponent<HerbivoreTag>(entity) == (std::string(type) == "herbivore"));
            REQUIRE(registry.HasComponent<PredatorTag>(entity) == (std::string(type) == "predator"));
        }
    }
}

TEST_CASE("Spawn validation rejects invalid requests without creating entities") {
    Registry registry;
    CommandQueue commands;
    const Config config;
    const SpawnHandler spawnHandler(registry, config);
    REQUIRE_THROWS(spawnHandler.SpawnRandom({{"type", "dragon"}, {"count", 1}}));
    REQUIRE_THROWS(spawnHandler.SpawnRandom({{"type", "plant"}, {"count", 0}}));
    REQUIRE_THROWS(spawnHandler.SpawnRandom({{"type", "plant"}, {"count", 71}}));
    REQUIRE_THROWS(spawnHandler.SpawnAt({{"type", "plant"}, {"count", 2}, {"coordinates", nlohmann::json::array()}}));
    REQUIRE_THROWS(spawnHandler.SpawnAt({{"type", "plant"}, {"count", 1}, {"coordinates", {{{"x", -1}, {"y", 0}}}}}));
    REQUIRE_FALSE(commands.Get().has_value());
    REQUIRE(GetOrganisms(registry).empty());
}

TEST_CASE("Organism spawner applies world bounds and returns entity identifiers") {
    Registry registry;
    const Config config;
    const OrganismSpawner spawner(registry, config.worldWidth, config.worldHeight);
    const Position boundary(config.worldWidth, config.worldHeight);
    const auto entity = spawner.SpawnAt(boundary, OrganismTemplate::Plant);
    REQUIRE(entity.has_value());
    REQUIRE(registry.HasComponent<PlantTag>(*entity));
    REQUIRE(registry.GetComponent<Position>(*entity).GetPosition() == boundary.GetPosition());
    REQUIRE_FALSE(spawner.SpawnAt(Position(-1, 0), OrganismTemplate::Plant).has_value());
    REQUIRE_FALSE(spawner.SpawnAt(Position(config.worldWidth + 1, 0), OrganismTemplate::Plant).has_value());
    REQUIRE(GetOrganisms(registry).size() == 1);
}

TEST_CASE("Random spawn stays in bounds and a closed queue rejects requests") {
    Registry registry;
    CommandQueue commands;
    const Config config;
    const SpawnHandler spawnHandler(registry, config);
    auto result = std::async(std::launch::async, [&commands, &spawnHandler] {
        return MCPGuard::Execute(commands, [&spawnHandler](const nlohmann::json& args) {
            return spawnHandler.SpawnRandom(args);
        }, {{"type", "plant"}, {"count", 3}});
    });
    auto command = SpawnTestHelper::TakeCommand(commands);
    REQUIRE(command.has_value());
    (*command)();
    const auto response = result.get();
    REQUIRE_FALSE(response.is_error.value_or(false));
    const auto output = nlohmann::json::parse(std::get<mcp::TextContent>(response.content.at(0)).text);
    REQUIRE(output.at("entities").size() == 3);
    for (const auto& item : output.at("entities")) {
        REQUIRE(item.at("x").get<double>() >= 0);
        REQUIRE(item.at("x").get<double>() < config.worldWidth);
        REQUIRE(item.at("y").get<double>() >= 0);
        REQUIRE(item.at("y").get<double>() < config.worldHeight);
    }
    commands.Close();
    const auto rejected = MCPGuard::Execute(commands, [&spawnHandler](const nlohmann::json& args) {
        return spawnHandler.SpawnRandom(args);
    }, {{"type", "plant"}, {"count", 1}});
    REQUIRE(rejected.is_error.value_or(false));
}

TEST_CASE("Closing the queue releases pending results") {
    CommandQueue commands;
    auto promise = std::make_shared<std::promise<void>>();
    auto future = promise->get_future();
    REQUIRE(commands.Push([promise] { promise->set_value(); }));
    promise.reset();
    commands.Close();
    REQUIRE(future.wait_for(std::chrono::seconds(1)) == std::future_status::ready);
    REQUIRE_THROWS_AS(future.get(), std::future_error);
}

TEST_CASE("MCP guard returns errors from arbitrary queued handlers") {
    CommandQueue commands;
    auto result = std::async(std::launch::async, [&commands] {
        return MCPGuard::Execute(commands, [](const nlohmann::json&) -> nlohmann::json {
            throw std::runtime_error("test failure");
        }, nlohmann::json::object());
    });
    auto command = SpawnTestHelper::TakeCommand(commands);
    REQUIRE(command.has_value());
    (*command)();
    const auto response = result.get();
    REQUIRE(response.is_error.value_or(false));
    REQUIRE(std::get<mcp::TextContent>(response.content.at(0)).text == "test failure");
}

TEST_CASE("Stopping the queue releases a waiting spawn handler") {
    Registry registry;
    CommandQueue commands;
    const Config config;
    const SpawnHandler spawnHandler(registry, config);
    auto result = std::async(std::launch::async, [&commands, &spawnHandler] {
        return MCPGuard::Execute(commands, [&spawnHandler](const nlohmann::json& args) {
            return spawnHandler.SpawnRandom(args);
        }, {{"type", "plant"}, {"count", 1}});
    });
    commands.Close();
    REQUIRE(result.wait_for(std::chrono::seconds(2)) == std::future_status::ready);
    REQUIRE(result.get().is_error.value_or(false));
    REQUIRE(GetOrganisms(registry).empty());
}

TEST_CASE("ECS queries follow component additions and removals") {
    Registry registry;
    const Entity entity = registry.CreateEntity();
    registry.AddComponent(entity, Position(3, 5));
    auto countMoving = [&]() {
        unsigned count = 0;
        registry.Each<Position, Movement>([&](Entity, const Position&, const Movement&) {
            ++count;
        });
        return count;
    };

    REQUIRE(countMoving() == 0);
    registry.AddComponent(entity, Movement(2, 1));
    REQUIRE(countMoving() == 1);
    registry.RemoveComponent<Movement>(entity);
    REQUIRE(countMoving() == 0);
    registry.AddComponent(entity, Movement(3, 1));
    REQUIRE(countMoving() == 1);
    registry.RemoveEntity(entity);
    REQUIRE(countMoving() == 0);
    REQUIRE_FALSE(registry.HasComponent<Position>(entity));
    REQUIRE(registry.FindNearby(Position(3, 5), 1).empty());
}

TEST_CASE("Each matches all components when the middle pool is smallest") {
    Registry registry;
    const auto moving = registry.SpawnHerbivore(Position(3, 5));
    registry.SpawnPlant(Position(7, 9));
    const auto incomplete = registry.CreateEntity();
    registry.AddComponent(incomplete, Movement(2, 1));
    registry.AddComponent(incomplete, Position(1, 2));
    registry.SpawnPlant(Position(4, 6));

    std::vector<Entity> matched;
    registry.Each<Position, Movement, Energy>([&](Entity entity, const Position& position, const Movement& movement, Energy& energy) {
        matched.push_back(entity);
        energy.ConsumeEnergy(position.GetX() + movement.GetEnergyPerMeter());
    });

    REQUIRE(matched == std::vector<Entity>{moving});
    REQUIRE(registry.GetComponent<Energy>(moving).GetCurrentEnergy() == Catch::Approx(46.98));
}

TEST_CASE("Photosynthesis increases energy up to the maximum") {
    Registry registry;
    const Config config;
    const Entity plant = registry.SpawnPlant(Position(0, 0), 5, 10);
    PhotosynthesisSystem{}.Run(registry, Time{0.5}, config);
    REQUIRE(registry.GetComponent<Energy>(plant).GetCurrentEnergy() == Catch::Approx(7));
    PhotosynthesisSystem{}.Run(registry, Time{10}, config);
    REQUIRE(registry.GetComponent<Energy>(plant).GetCurrentEnergy() == 10);
    MetabolismSystem{}.Run(registry, Time{5}, config);
    REQUIRE(registry.GetComponent<Energy>(plant).GetCurrentEnergy() == Catch::Approx(7.5));
}

TEST_CASE("Movement consumes energy for actual distance") {
    Registry registry;
    const Config config{.worldWidth = 10, .worldHeight = 10, .randomTurnsPerSecond = 0};
    auto generator = std::make_shared<std::mt19937>(config.randomSeed);
    const Entity entity = registry.SpawnHerbivore(Position(8, 5), 10, 10);
    registry.AddComponent(entity, Movement(5, 2));
    registry.AddComponent(entity, Velocity(5));
    registry.AddComponent(entity, Direction::East);

    MovementSystem{}.Run(registry, Time{1}, config, generator);
    REQUIRE(registry.GetComponent<Position>(entity).GetX() == 10);
    REQUIRE(registry.GetComponent<Energy>(entity).GetCurrentEnergy() == Catch::Approx(6));
    MovementSystem{}.Run(registry, Time{1}, config, generator);
    REQUIRE(registry.GetComponent<Energy>(entity).GetCurrentEnergy() == Catch::Approx(6));
    registry.AddComponent(entity, Direction::West);
    MovementSystem{}.Run(registry, Time{1}, config, generator);
    REQUIRE(registry.GetComponent<Position>(entity).GetX() == Catch::Approx(7));
    REQUIRE(registry.GetComponent<Energy>(entity).GetCurrentEnergy() == 0);

    DeathSystem{}.Run(registry);
    REQUIRE_FALSE(registry.HasComponent<Energy>(entity));
    REQUIRE(registry.FindNearby(Position(7, 5), 1).empty());
}

TEST_CASE("Movement can randomly change direction after a step") {
    Registry registry;
    const Config config{.randomTurnsPerSecond = 1};
    auto generator = std::make_shared<std::mt19937>(config.randomSeed);
    const Entity entity = registry.CreateEntity();
    registry.AddComponent(entity, Position(10, 10));
    registry.AddComponent(entity, Velocity(2));
    registry.AddComponent(entity, Direction::East);

    MovementSystem{}.Run(registry, Time{1}, config, generator);
    REQUIRE(registry.GetComponent<Position>(entity).GetX() == 12);
    REQUIRE(registry.GetComponent<Direction>(entity) != Direction::East);
}

TEST_CASE("Feeding transfers only available energy to a suitable consumer") {
    Registry registry;
    const Entity eater = registry.SpawnHerbivore(Position(20, 20), 8, 10);
    const Entity unsuitable = registry.SpawnPredator(Position(20, 20), 10, 10);
    const Entity plant = registry.SpawnPlant(Position(21, 20), 5, 10);

    FeedingSystem{}.Run(registry, Time{1});
    REQUIRE(registry.GetComponent<Energy>(eater).GetCurrentEnergy() == 10);
    REQUIRE(registry.GetComponent<Energy>(plant).GetCurrentEnergy() == 3);
    REQUIRE(registry.GetComponent<Energy>(unsuitable).GetCurrentEnergy() == 10);
    FeedingSystem{}.Run(registry, Time{1});
    REQUIRE(registry.GetComponent<Energy>(plant).GetCurrentEnergy() == 3);
}

TEST_CASE("Several consumers cannot overdraw a shared food source") {
    Registry registry;
    const Entity first = registry.SpawnHerbivore(Position(10, 10), 1, 10);
    const Entity second = registry.SpawnHerbivore(Position(10, 11), 1, 10);
    const Entity food = registry.SpawnPlant(Position(10, 10), 5, 10);
    FeedingSystem{}.Run(registry, Time{1});

    const auto firstEnergy = registry.GetComponent<Energy>(first).GetCurrentEnergy();
    const auto secondEnergy = registry.GetComponent<Energy>(second).GetCurrentEnergy();
    REQUIRE(firstEnergy + secondEnergy == Catch::Approx(7));
    REQUIRE(firstEnergy <= 10);
    REQUIRE(secondEnergy <= 10);
    REQUIRE(registry.GetComponent<Energy>(food).GetCurrentEnergy() == 0);
}

TEST_CASE("Food type component controls whether an entity can be eaten") {
    Registry registry;
    const Entity eater = registry.SpawnHerbivore(Position(20, 20), 1, 20);
    const Entity food = registry.SpawnPlant(Position(21, 20), 10, 10);
    REQUIRE(registry.GetComponent<FoodType>(food) == FoodType::Plant);
    REQUIRE(registry.GetComponent<FoodType>(eater) == FoodType::Animal);

    ToggleComponent(registry, food, FoodType::Plant);
    REQUIRE_FALSE(registry.HasComponent<FoodType>(food));
    FeedingSystem{}.Run(registry, Time{1});
    REQUIRE(registry.GetComponent<Energy>(eater).GetCurrentEnergy() == 1);

    ToggleComponent(registry, food, FoodType::Plant);
    FeedingSystem{}.Run(registry, Time{1});
    REQUIRE(registry.GetComponent<Energy>(eater).GetCurrentEnergy() == 9);
    REQUIRE(registry.GetComponent<Energy>(food).GetCurrentEnergy() == 2);
}

TEST_CASE("Toxic food drains energy unless the eater is resistant") {
    Registry registry;
    const Entity eater = registry.SpawnHerbivore(Position(20, 20), 9, 20);
    const Entity food = registry.SpawnPlant(Position(21, 20), 6, 10);
    registry.AddComponent(food, Toxicity{});

    FeedingSystem{}.Run(registry, Time{1});
    REQUIRE(registry.GetComponent<Energy>(eater).GetCurrentEnergy() == 3);
    REQUIRE(registry.GetComponent<Energy>(food).GetCurrentEnergy() == 0);

    registry.GetComponent<Energy>(food).AddEnergy(6);
    registry.AddComponent(eater, ToxicityResistance{});
    FeedingSystem{}.Run(registry, Time{1});
    REQUIRE(registry.GetComponent<Energy>(eater).GetCurrentEnergy() == 9);
    REQUIRE(registry.GetComponent<Energy>(food).GetCurrentEnergy() == 0);
}

TEST_CASE("MultiplyComponentForAll scales every owner regardless of tag") {
    Registry registry;
    MutationHandler handler(registry);
    const auto plant = registry.SpawnPlant(Position(10, 10));
    const auto animal = registry.SpawnHerbivore(Position(20, 10));
    const auto other = registry.SpawnPredator(Position(30, 10));
    registry.AddComponent(animal, Photosynthesis(2));

    const nlohmann::json args{{"component", "Photosynthesis"}};
    REQUIRE(handler.MultiplyForAll(args).at("count") == 2);
    REQUIRE(registry.GetComponent<Photosynthesis>(plant).GetEnergyPerSecond() == 6);
    REQUIRE(registry.GetComponent<Photosynthesis>(animal).GetEnergyPerSecond() == 3);
    REQUIRE_FALSE(registry.HasComponent<Photosynthesis>(other));
}

TEST_CASE("MultiplyComponent scales movement only on matching organisms with movement") {
    Registry registry;
    MutationHandler handler(registry);
    const auto moving = registry.SpawnHerbivore(Position(10, 10));
    const auto stationary = registry.SpawnHerbivore(Position(20, 10));
    const auto predator = registry.SpawnPredator(Position(30, 10));
    ToggleMovement(registry, stationary);

    const nlohmann::json args{{"type", "herbivore"}, {"component", "Movement"}, {"factor", 1.5}};
    REQUIRE(handler.Multiply(args).at("count") == 1);
    const auto& movement = registry.GetComponent<Movement>(moving);
    REQUIRE(movement.GetNormalSpeed() == 45);
    REQUIRE(movement.GetEnergyPerMeter() == Catch::Approx(0.03));
    REQUIRE(registry.GetComponent<Velocity>(moving).GetVelocity() == 45);
    REQUIRE_FALSE(registry.HasComponent<Movement>(stationary));
    REQUIRE(registry.GetComponent<Movement>(predator).GetNormalSpeed() == 30);
}

TEST_CASE("Mutation checks the component mutation probability once") {
    Registry registry;
    const Entity entity = registry.CreateEntity();
    const Config config{.mutationProbability = 0};
    std::mt19937 generator(3);
    std::mt19937 expected(3);
    expected();

    MutateOffspring(registry, entity, config, generator);
    REQUIRE(generator == expected);
}

TEST_CASE("A nearby search checks actual distance and updates the spatial index") {
    Registry registry;
    const Entity first = registry.CreateEntity();
    const Entity second = registry.CreateEntity();
    const Entity distant = registry.CreateEntity();
    registry.AddComponent(first, Position(1.9, 0.1));
    registry.AddComponent(second, Position(2.1, 0.1));
    registry.AddComponent(distant, Position(0.1, 1.9));
    auto nearby = registry.FindNearby(Position(1.9, 0.1), 0.3);
    std::ranges::sort(nearby);
    REQUIRE(nearby == std::vector<Entity>{first, second});

    registry.AddComponent(second, Position(8, 8));
    REQUIRE(registry.FindNearby(Position(1.9, 0.1), 0.3) == std::vector<Entity>{first});
    registry.RemoveComponent<Position>(second);
    REQUIRE(registry.FindNearby(Position(8, 8), 0).empty());
    registry.Clear();
    REQUIRE(registry.FindNearby(Position(1.9, 0.1), 100).empty());
}

TEST_CASE("Movement is limited at every world boundary") {
    Registry registry;
    const Config config{.worldWidth = 10, .worldHeight = 20};
    auto generator = std::make_shared<std::mt19937>(config.randomSeed);
    const Entity entity = registry.CreateEntity();
    registry.AddComponent(entity, Position(5, 10));
    registry.AddComponent(entity, Velocity(100));
    registry.AddComponent(entity, Direction::East);
    MovementSystem{}.Run(registry, Time{1}, config, generator);
    REQUIRE(registry.GetComponent<Position>(entity).GetX() == 10);
    registry.AddComponent(entity, Direction::West);
    MovementSystem{}.Run(registry, Time{1}, config, generator);
    REQUIRE(registry.GetComponent<Position>(entity).GetX() == 0);
    registry.AddComponent(entity, Direction::North);
    MovementSystem{}.Run(registry, Time{1}, config, generator);
    REQUIRE(registry.GetComponent<Position>(entity).GetY() == 20);
    registry.AddComponent(entity, Direction::South);
    MovementSystem{}.Run(registry, Time{1}, config, generator);
    REQUIRE(registry.GetComponent<Position>(entity).GetY() == 0);
}

TEST_CASE("Fleeing prioritizes the nearest threat and handles coincident positions") {
    Registry registry;
    const Entity prey = registry.SpawnHerbivore(Position(50, 50));
    const Entity nearest = registry.SpawnPredator(Position(53, 50));
    const Entity other = registry.SpawnPredator(Position(50, 60));
    FleeSystem{}.Run(registry);
    REQUIRE(registry.GetComponent<Direction>(prey) == Direction::West);
    REQUIRE(registry.GetComponent<Velocity>(prey).GetVelocity() == 42);
    registry.RemoveEntity(nearest);
    FleeSystem{}.Run(registry);
    REQUIRE(registry.GetComponent<Direction>(prey) == Direction::South);
    registry.AddComponent(other, Position(50, 50));
    FleeSystem{}.Run(registry);
    REQUIRE(registry.GetComponent<Direction>(prey) == Direction::South);
    registry.RemoveEntity(other);
    FleeSystem{}.Run(registry);
    REQUIRE(registry.GetComponent<Velocity>(prey).GetVelocity() == 30);
}

TEST_CASE("Division conserves energy and creates two distinct children inside the world") {
    Registry registry;
    const Config config{.mutationProbability = 0};
    auto generator = std::make_shared<std::mt19937>(config.randomSeed);
    const Entity parent = registry.SpawnPlant(Position(config.worldWidth, config.worldHeight), 80);
    ReproductionSystem{}.Run(registry, Time{10}, config, generator);
    REQUIRE(GetOrganisms(registry) == std::vector<Entity>{parent});
    registry.GetComponent<Energy>(parent).AddEnergy(20);
    ReproductionSystem{}.Run(registry, Time{0}, config, generator);
    REQUIRE_FALSE(registry.HasComponent<Energy>(parent));
    const auto children = GetOrganisms(registry);
    REQUIRE(children.size() == 2);
    REQUIRE(registry.GetComponent<Position>(children[0]).GetPosition() != registry.GetComponent<Position>(children[1]).GetPosition());
    for (const Entity child : children) {
        const auto& position = registry.GetComponent<Position>(child);
        REQUIRE(registry.HasComponent<PlantTag>(child));
        REQUIRE(registry.GetComponent<Energy>(child).GetCurrentEnergy() == 50);
        REQUIRE(position.GetX() >= 0);
        REQUIRE(position.GetX() <= config.worldWidth);
        REQUIRE(position.GetY() >= 0);
        REQUIRE(position.GetY() <= config.worldHeight);
        REQUIRE(std::hypot(position.GetX() - config.worldWidth, position.GetY() - config.worldHeight) <= 15);
    }
}

TEST_CASE("Reproduction respects the interval and does not inherit mutations") {
    Registry registry;
    const Config config{.mutationProbability = 0};
    auto generator = std::make_shared<std::mt19937>(config.randomSeed);
    const Entity parent = registry.SpawnHerbivore(Position(10, 10), 100);
    registry.AddComponent(parent, Photosynthesis(4));
    registry.RemoveComponent<Flee>(parent);
    ReproductionSystem{}.Run(registry, Time{9}, config, generator);
    REQUIRE(GetOrganisms(registry) == std::vector<Entity>{parent});
    ReproductionSystem{}.Run(registry, Time{1}, config, generator);
    const auto entities = GetOrganisms(registry);
    REQUIRE(entities.size() == 2);
    const Entity child = entities.back();
    REQUIRE(registry.HasComponent<Photosynthesis>(parent));
    REQUIRE_FALSE(registry.HasComponent<Flee>(parent));
    REQUIRE_FALSE(registry.HasComponent<Photosynthesis>(child));
    REQUIRE(registry.HasComponent<Flee>(child));
    REQUIRE(registry.HasComponent<HerbivoreTag>(child));
    REQUIRE(registry.GetComponent<Energy>(parent).GetCurrentEnergy() == 50);
    REQUIRE(registry.GetComponent<Energy>(child).GetCurrentEnergy() == 50);
    REQUIRE(registry.GetComponent<Reproduction>(parent).GetElapsedTime() == Time{0});
}

TEST_CASE("A mutation adds photosynthesis to an offspring") {
    Registry registry;
    const Config config{.mutationProbability = 1};
    auto generator = std::make_shared<std::mt19937>(48);
    const Entity parent = registry.SpawnHerbivore(Position(10, 10), 100);

    ReproductionSystem{}.Run(registry, Time{10}, config, generator);
    const auto entities = GetOrganisms(registry);
    REQUIRE(entities.size() == 2);
    const Entity child = entities.back();
    REQUIRE(registry.HasComponent<Photosynthesis>(child));
    REQUIRE_FALSE(registry.HasComponent<Photosynthesis>(parent));
    REQUIRE(registry.HasComponent<Flee>(child));
    REQUIRE(registry.HasComponent<Movement>(child));
    REQUIRE(registry.HasComponent<Diet>(child));
    REQUIRE(registry.HasComponent<Metabolism>(child));
    REQUIRE(registry.HasComponent<FoodType>(child));
    REQUIRE(registry.HasComponent<Reproduction>(child));

    PhotosynthesisSystem{}.Run(registry, Time{1}, config);
    REQUIRE(registry.GetComponent<Energy>(child).GetCurrentEnergy() == 54);
    REQUIRE(registry.GetComponent<Energy>(parent).GetCurrentEnergy() == 50);
}

TEST_CASE("A newly acquired movement capability is used by the movement system") {
    Registry registry;
    const Config config;
    auto generator = std::make_shared<std::mt19937>(config.randomSeed);
    const Entity plant = registry.SpawnPlant(Position(10, 10));
    ToggleMovement(registry, plant);
    REQUIRE(registry.HasComponent<Movement>(plant));
    REQUIRE(registry.HasComponent<Velocity>(plant));
    REQUIRE(registry.HasComponent<Direction>(plant));
    MovementSystem{}.Run(registry, Time{1}, config, generator);
    REQUIRE(registry.GetComponent<Position>(plant).GetY() > 10);
    ToggleMovement(registry, plant);
    REQUIRE_FALSE(registry.HasComponent<Movement>(plant));
    REQUIRE_FALSE(registry.HasComponent<Velocity>(plant));
    REQUIRE_FALSE(registry.HasComponent<Direction>(plant));
}

TEST_CASE("Display statistics reflect living organisms and their current capabilities") {
    Registry registry;
    const Entity plant = registry.SpawnPlant(Position(0, 0));
    const Entity herbivore = registry.SpawnHerbivore(Position(5, 0));
    registry.SpawnPredator(Position(10, 0));
    registry.SpawnPlant(Position(15, 0), 0);
    registry.AddComponent(herbivore, Photosynthesis(4));
    registry.RemoveComponent<Photosynthesis>(plant);
    const auto statistics = SimulationStatisticsSystem{}.Run(registry);
    REQUIRE(statistics.alive == 3);
    REQUIRE(statistics.photosynthesis == 1);
    REQUIRE(statistics.plantDiet == 1);
    REQUIRE(statistics.animalDiet == 1);
    REQUIRE(statistics.movement == 2);
}

TEST_CASE("Organism templates share common component values") {
    Registry registry;
    const Entity plant = registry.SpawnPlant(Position(0, 0));
    const Entity herbivore = registry.SpawnHerbivore(Position(10, 0));
    const Entity predator = registry.SpawnPredator(Position(20, 0));

    for (const Entity entity : {plant, herbivore, predator}) {
        REQUIRE(registry.GetComponent<Metabolism>(entity).GetEnergyPerSecond() == Catch::Approx(0.5));
        REQUIRE(registry.GetComponent<Reproduction>(entity).GetInterval() == Time{10});
        REQUIRE(registry.GetComponent<Renderable>(entity).GetSize() == Catch::Approx(7));
    }
    REQUIRE(registry.GetComponent<Movement>(herbivore).GetNormalSpeed() == registry.GetComponent<Movement>(predator).GetNormalSpeed());
    REQUIRE(registry.GetComponent<Movement>(herbivore).GetEnergyPerMeter() == registry.GetComponent<Movement>(predator).GetEnergyPerMeter());
    REQUIRE(registry.GetComponent<Diet>(herbivore).GetDetectionRadius() == registry.GetComponent<Diet>(predator).GetDetectionRadius());
    REQUIRE(registry.GetComponent<Diet>(herbivore).GetEatingRadius() == registry.GetComponent<Diet>(predator).GetEatingRadius());
    REQUIRE(registry.GetComponent<Diet>(herbivore).GetEnergyPerSecond() == registry.GetComponent<Diet>(predator).GetEnergyPerSecond());
}

TEST_CASE("World pause single step speed and restart control simulation time") {
    Registry registry;
    CommandQueue commands;
    const Config config{.initialPlantCount = 1, .initialHerbivoreCount = 1, .initialPredatorCount = 0};
    World world(registry, config, commands);
    world.Reset();
    const auto initialPosition = registry.GetComponent<Position>(1).GetPosition();

    world.SetPaused(true);
    world.Advance(Time{1});
    REQUIRE(world.GetElapsedTime() == Time{0});
    REQUIRE(registry.GetComponent<Energy>(1).GetCurrentEnergy() == 50);
    REQUIRE(world.SpawnAt(Position(3, 4), OrganismTemplate::Plant));
    REQUIRE(GetOrganisms(registry).size() == 3);
    REQUIRE_FALSE(world.SpawnAt(Position(-1, 4), OrganismTemplate::Plant));
    world.Step();
    REQUIRE(world.GetElapsedTime().count() == Catch::Approx(1.0 / config.physicUpdatesPerSecond));
    world.SetSpeed(2);
    world.SetPaused(false);
    world.Advance(Time{0.5});
    REQUIRE(world.GetElapsedTime().count() == Catch::Approx(1.0 + 1.0 / config.physicUpdatesPerSecond));
    world.Reset();
    REQUIRE(world.GetElapsedTime() == Time{0});
    REQUIRE(GetOrganisms(registry).size() == 2);
    REQUIRE(registry.GetComponent<Position>(1).GetPosition() == initialPosition);
    REQUIRE(registry.GetComponent<Energy>(1).GetCurrentEnergy() == 50);
}
