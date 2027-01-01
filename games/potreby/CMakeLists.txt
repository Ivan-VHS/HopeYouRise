cmake_minimum_required(VERSION 3.16)
project(PotrebyReferenceGame VERSION 0.5.0 LANGUAGES CXX)

include(CTest)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(potreby_game STATIC
    src/combat_simulation.cpp
    src/presentation.cpp
    src/replay.cpp
)
target_include_directories(potreby_game PUBLIC include)

if(MSVC)
    target_compile_options(potreby_game PRIVATE /W4 /permissive-)
else()
    target_compile_options(potreby_game PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(BUILD_TESTING)
    add_executable(potreby-combat-tests tests/combat_tests.cpp)
    target_link_libraries(potreby-combat-tests PRIVATE potreby_game)
    add_test(NAME potreby-combat COMMAND potreby-combat-tests)

    add_executable(potreby-replay-tests tests/replay_tests.cpp)
    target_link_libraries(potreby-replay-tests PRIVATE potreby_game)
    add_test(NAME potreby-replay COMMAND potreby-replay-tests)

    add_executable(potreby-runtime-tests tests/runtime_tests.cpp)
    target_link_libraries(potreby-runtime-tests PRIVATE potreby_game)
    add_test(NAME potreby-runtime COMMAND potreby-runtime-tests)
endif()
