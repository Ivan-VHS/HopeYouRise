cmake_minimum_required(VERSION 3.16)
project(HYR VERSION 3.0.0 LANGUAGES C)

include(CTest)
option(HYR_ENABLE_TESTS "Build HYR regression tests" ON)
option(HYR_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(hyr STATIC
    src/hyr.c
    src/render.c
    src/render_plus.c
    src/animation.c
    src/collision.c
    src/physics.c
    src/rollback.c
    src/scene.c
    src/techniques.c
    src/texture_import.c
)
target_include_directories(hyr PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(hyr PUBLIC c_std_17)
set_target_properties(hyr PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(UNIX)
    target_link_libraries(hyr PUBLIC m)
endif()

if(MSVC)
    target_compile_options(hyr PRIVATE /W4 /sdl)
else()
    target_compile_options(hyr PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(HYR_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(hyr PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(hyr PUBLIC -fsanitize=address,undefined)
endif()

if(HYR_ENABLE_TESTS)
    add_executable(hyr-core-tests tests/test_hyr.c)
    target_link_libraries(hyr-core-tests PRIVATE hyr)
    add_test(NAME hyr-core COMMAND hyr-core-tests)

    add_executable(hyr-systems-tests tests/test_hyr_systems.c)
    target_link_libraries(hyr-systems-tests PRIVATE hyr)
    add_test(NAME hyr-systems COMMAND hyr-systems-tests)

    add_executable(hyr-texture-tests tests/test_hyr_texture.c)
    target_link_libraries(hyr-texture-tests PRIVATE hyr)
    add_test(NAME hyr-texture-import COMMAND hyr-texture-tests)

    add_executable(hyr-render-plus-tests tests/test_render_plus.c)
    target_link_libraries(hyr-render-plus-tests PRIVATE hyr)
    add_test(NAME hyr-render-plus COMMAND hyr-render-plus-tests)

    add_executable(hyr-techniques-tests tests/test_techniques.c)
    target_link_libraries(hyr-techniques-tests PRIVATE hyr)
    add_test(NAME hyr-techniques COMMAND hyr-techniques-tests)

    add_executable(hyr-physics-tests tests/test_hyr_physics.c)
    target_link_libraries(hyr-physics-tests PRIVATE hyr)
    add_test(NAME hyr-physics COMMAND hyr-physics-tests)
endif()

include(GNUInstallDirs)
install(TARGETS hyr ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/hyr DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
