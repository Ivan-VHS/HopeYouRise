cmake_minimum_required(VERSION 3.20)

project(HopeYouRiseEngine VERSION 0.6.0 LANGUAGES C)

include(CTest)
include(GNUInstallDirs)
include(FetchContent)

option(HYR_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(HYR_ENABLE_ZIG_CONFORMANCE "Run the optional Zig numerical/geometry conformance tests" OFF)
option(HYR_BUILD_TOOLS "Build native HYR command-line tools" ON)
option(HYR_ENABLE_JOLT_PHYSICS "Build the Jolt-backed 3D rigid-body/CCD/joint backend (downloads Jolt 5.6.0)" OFF)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(hyr STATIC
    src/hyr.c
    src/scene.c
    src/input.c
    src/hyr_combat.c
    src/hyr_ai.c
    src/hyr_particles.c
    src/hyr_camera_rig.c
    src/hyr_system_graph.c
    src/broadphase.c
    src/navgrid.c
    src/event_bus.c
    src/render.c
    src/render_plus.c
    src/animation.c
    src/collision.c
    src/physics.c
    src/rollback.c
    src/replay.c
    src/techniques.c
    src/texture_import.c
    src/pack.c
)
target_include_directories(hyr PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(hyr PUBLIC c_std_17)
set_target_properties(hyr PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(hyr PRIVATE src/host_linux.c)
endif()

if(HYR_ENABLE_JOLT_PHYSICS)
    enable_language(CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)

    # Keep the physics runtime CPU-only here; Jolt's optional GPU compute
    # modules are unrelated to the HYR render backend.
    set(JPH_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(JPH_USE_DX12 OFF CACHE BOOL "" FORCE)
    set(JPH_USE_VK OFF CACHE BOOL "" FORCE)
    set(JPH_USE_MTL OFF CACHE BOOL "" FORCE)
    set(JPH_USE_CPU_COMPUTE OFF CACHE BOOL "" FORCE)
    set(TARGET_UNIT_TESTS OFF CACHE BOOL "" FORCE)
    set(TARGET_HELLO_WORLD OFF CACHE BOOL "" FORCE)
    set(TARGET_PERFORMANCE_TEST OFF CACHE BOOL "" FORCE)
    set(TARGET_SAMPLES OFF CACHE BOOL "" FORCE)
    set(TARGET_VIEWER OFF CACHE BOOL "" FORCE)
    set(ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
    set(ENABLE_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
    set(INTERPROCEDURAL_OPTIMIZATION OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        joltphysics
        GIT_REPOSITORY https://github.com/jrouwe/JoltPhysics.git
        GIT_TAG v5.6.0
        GIT_SHALLOW TRUE
        SOURCE_SUBDIR Build
    )
    FetchContent_MakeAvailable(joltphysics)

    target_sources(hyr PRIVATE src/physics3d_jolt.cpp)
    target_link_libraries(hyr PUBLIC Jolt)
    set_target_properties(hyr PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        LINKER_LANGUAGE CXX
    )
    target_compile_definitions(hyr PUBLIC HYR_ENABLE_JOLT_PHYSICS=1)
endif()

target_include_directories(hyr
    PUBLIC
        include
        $<INSTALL_INTERFACE:include>
)

set_target_properties(hyr PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(hyr PRIVATE /W4 /sdl)
else()
    target_compile_options(hyr PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(HYR_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(hyr PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(hyr PUBLIC -fsanitize=address,undefined)
endif()

# Stable C ABI for the C# desktop editor. The host owns the session and all
# file, window, device and pixel-buffer lifetimes.
add_library(hyr_editor_bridge SHARED src/editor_bridge.c)
target_include_directories(hyr_editor_bridge
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(hyr_editor_bridge PRIVATE hyr)
set_target_properties(hyr_editor_bridge PROPERTIES
    WINDOWS_EXPORT_ALL_SYMBOLS ON
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(hyr_editor_bridge PRIVATE /W4 /sdl)
else()
    target_compile_options(hyr_editor_bridge PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

# Native module consumed by Reaper's portfolio provider loader.
set(HYR_REAPER_PROVIDER_INCLUDE_DIR
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../integrations/reaper/include
)
add_library(hyr_reaper_provider SHARED src/reaper_provider.c)
target_include_directories(hyr_reaper_provider
    PUBLIC
        include
        ${HYR_REAPER_PROVIDER_INCLUDE_DIR}
)
target_link_libraries(hyr_reaper_provider PRIVATE hyr)
set_target_properties(hyr_reaper_provider PROPERTIES
    OUTPUT_NAME "hyr_reaper_provider"
    WINDOWS_EXPORT_ALL_SYMBOLS ON
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(hyr_reaper_provider PRIVATE /W4 /sdl)
else()
    target_compile_options(hyr_reaper_provider PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(HYR_BUILD_TOOLS)
    add_executable(hyr-pack-cook tools/hyr_pack_cook.c)
    target_link_libraries(hyr-pack-cook PRIVATE hyr)
    set_target_properties(hyr-pack-cook PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(hyr-pack-cook PRIVATE /W4 /sdl)
    else()
        target_compile_options(hyr-pack-cook PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endif()

if(BUILD_TESTING)
    foreach(test_name IN ITEMS
        test_hyr
        test_render_plus
        test_techniques
        test_hyr_systems
        test_hyr_texture
        test_pack
        test_hyr_physics
        test_hyr_replay
        test_hyr_rollback
        test_runtime_expansion
    )
        add_executable(${test_name} tests/${test_name}.c)
        target_link_libraries(${test_name} PRIVATE hyr)
        set_target_properties(${test_name} PROPERTIES
            C_STANDARD 17
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
        )
        if(MSVC)
            target_compile_options(${test_name} PRIVATE /W4 /UNDEBUG)
        else()
            target_compile_options(${test_name} PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
            )
        endif()
        add_test(NAME hyr-${test_name} COMMAND ${test_name})
    endforeach()

    add_executable(test_reaper_provider tests/test_reaper_provider.c)
    target_link_libraries(test_reaper_provider PRIVATE hyr_reaper_provider hyr)
    set_target_properties(test_reaper_provider PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(test_reaper_provider PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(test_reaper_provider PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
        )
    endif()
    add_test(NAME hyr-reaper-provider COMMAND test_reaper_provider)

    # The optional browser inspection tool has a dependency-free Node contract suite.
    find_program(HYR_NODE_EXECUTABLE NAMES node)
    if(HYR_NODE_EXECUTABLE)
        add_test(
            NAME hyr-frame-inspector-contract
            COMMAND "${HYR_NODE_EXECUTABLE}" --test
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/frame-inspector/tests/frame-inspector.test.mjs"
        )
    endif()

    add_executable(test_editor_bridge tests/test_editor_bridge.c)
    target_link_libraries(test_editor_bridge PRIVATE hyr_editor_bridge)
    set_target_properties(test_editor_bridge PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(test_editor_bridge PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(test_editor_bridge PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
        )
    endif()
    add_test(NAME hyr-editor-bridge COMMAND test_editor_bridge)

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_executable(test_host_linux tests/test_host_linux.c)
        target_link_libraries(test_host_linux PRIVATE hyr)
        set_target_properties(test_host_linux PROPERTIES
            C_STANDARD 17
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
        )
        if(NOT MSVC)
            target_compile_options(test_host_linux PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
            )
        endif()
        add_test(NAME hyr-test_host_linux COMMAND test_host_linux)
    endif()

    if(HYR_ENABLE_JOLT_PHYSICS)
        add_executable(test_physics3d tests/test_physics3d.cpp)
        target_link_libraries(test_physics3d PRIVATE hyr)
        set_target_properties(test_physics3d PROPERTIES
            CXX_STANDARD 17
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
        )
        add_test(NAME hyr-test_physics3d COMMAND test_physics3d)
    endif()

    if(HYR_ENABLE_ZIG_CONFORMANCE)
        find_program(HYR_ZIG_EXECUTABLE NAMES zig)
        if(NOT HYR_ZIG_EXECUTABLE)
            message(FATAL_ERROR "HYR_ENABLE_ZIG_CONFORMANCE requires Zig; see engine/hyr/zig/README.md")
        endif()
        add_test(
            NAME hyr-zig-conformance
            COMMAND "${HYR_ZIG_EXECUTABLE}" test "${CMAKE_CURRENT_SOURCE_DIR}/zig/src/hyr.zig"
        )
    endif()

endif()

include(GNUInstallDirs)
install(TARGETS hyr ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(TARGETS hyr_editor_bridge
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
if(HYR_BUILD_TOOLS)
    install(TARGETS hyr-pack-cook RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
install(TARGETS hyr_reaper_provider
    RUNTIME DESTINATION ${CMAKE_INSTALL_LIBDIR}/reaper/providers
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/reaper/providers
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}/reaper/providers
)
install(FILES
    ${HYR_REAPER_PROVIDER_INCLUDE_DIR}/reaper/ecosystem_provider.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/reaper
)
install(DIRECTORY include/hyr/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr)
