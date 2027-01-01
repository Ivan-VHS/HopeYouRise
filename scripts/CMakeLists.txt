cmake_minimum_required(VERSION 3.16)
project(HopeYouRise LANGUAGES C)

option(HYR_ENABLE_TESTS "Build the HYR native regression suite" ON)
option(HYR_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_subdirectory(engine/hyr)
