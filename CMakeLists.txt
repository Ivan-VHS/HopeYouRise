cmake_minimum_required(VERSION 3.16)
project(HopeYouRise LANGUAGES C)

option(HYR_ENABLE_TESTS "Build the HYR native regression suite" ON)
option(HYR_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

# engine/hyr requires CMake 3.20; keep the top-level configure contract aligned.
if(HYR_ENABLE_TESTS)
    set(BUILD_TESTING ON CACHE BOOL "Build HYR tests" FORCE)
else()
    set(BUILD_TESTING OFF CACHE BOOL "Build HYR tests" FORCE)
endif()

add_subdirectory(engine/hyr)
