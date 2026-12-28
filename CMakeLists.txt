cmake_minimum_required(VERSION 4.0)
project(OOD_ECS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
FetchContent_Declare(
    mcp
    GIT_REPOSITORY https://github.com/Neumann-Labs/mcp-cpp.git
    GIT_TAG main
)

FetchContent_MakeAvailable(mcp)

if(APPLE AND EXISTS "/opt/homebrew/opt/sfml")
    list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew/opt/sfml")
endif()
find_package(SFML 3 COMPONENTS Graphics REQUIRED)

add_executable(OOD_ECS main.cpp
        src/component/position.h
        src/entitity/entity.h
        src/component/direction.h
        src/registry/registry.h
        src/registry/entityfactory.h
        src/registry/componentpool.h
        src/world/world.h
        src/system/movement.h
        src/component/velocity.h
        src/common/time.h
        src/common/random.h
        src/component/energy.h
        src/component/movement.h
        src/component/metabolism.h
        src/component/photosynthesis.h
        src/component/foodtype.h
        src/component/diet.h
        src/component/flee.h
        src/component/reproduction.h
        src/component/renderable.h
        src/common/config.h
        src/world/spatialgrid.h
        src/system/photosynthesis.h
        src/system/metabolism.h
        src/system/directionchoose.h
        src/system/flee.h
        src/system/helper/target.h
        src/system/helper/mutation.h
        src/system/feeding.h
        src/system/reproduction.h
        src/component/tags.h
        src/system/death.h
        src/system/simulationstatistics.h
        src/system/render.h
        src/mcp/server.h
        src/mcp/handlers/spawnhandler.h
        src/mcp/handlers/mutationhandler.h
        src/mcp/handlers/simulationhandler.h
        src/mcp/handlers/worldinfohandler.h
        src/world/organismspawner.h
        src/common/organismtemplate.h
        src/command/command.h)

target_link_libraries(OOD_ECS PRIVATE SFML::Graphics mcp::http)

include(CTest)
if(BUILD_TESTING)
    if(APPLE AND EXISTS "/opt/homebrew/opt/catch2")
        list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew/opt/catch2")
    endif()
    find_package(Catch2 3 REQUIRED)
    add_executable(OOD_ECS_Tests src/test/Test.cpp)
    target_link_libraries(OOD_ECS_Tests PRIVATE Catch2::Catch2WithMain SFML::Graphics mcp::http)
    include(Catch)
    catch_discover_tests(OOD_ECS_Tests)
endif()
