cmake_minimum_required(VERSION 3.16)

project(HopeYouRiseEngine VERSION 0.5.0 LANGUAGES C)

include(CTest)
include(GNUInstallDirs)

option(HYR_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(HYR_ENABLE_ZIG_CONFORMANCE "Run the optional Zig numerical/geometry conformance tests" OFF)
option(HYR_BUILD_TOOLS "Build native HYR command-line tools" ON)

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
    src/scene.c
    src/rollback.c
    src/techniques.c
    src/texture_import.c
    src/pack.c
)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(hyr PRIVATE src/host_linux.c)
endif()

target_include_directories(hyr
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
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
    if(UNIX)
        target_link_libraries(hyr PUBLIC m)
    endif()
endif()

if(HYR_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(hyr PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(hyr PUBLIC -fsanitize=address,undefined)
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

install(TARGETS hyr ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
if(HYR_BUILD_TOOLS)
    install(TARGETS hyr-pack-cook RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
install(DIRECTORY include/hyr/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr)
