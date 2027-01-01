cmake_minimum_required(VERSION 3.16)

project(HopeYouRiseEngine VERSION 0.4.0 LANGUAGES C)

include(CTest)
include(GNUInstallDirs)

option(HYR_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(HYR_ENABLE_ZIG_CONFORMANCE "Run the optional Zig numerical/geometry conformance tests" OFF)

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
)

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


# Stable C ABI used by the C# authoring shell. The host owns the session and
# buffer lifetimes; this library does not discover files or access devices.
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

if(BUILD_TESTING)
    foreach(test_name IN ITEMS
        test_hyr
        test_render_plus
        test_techniques
        test_hyr_systems
        test_hyr_texture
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


    add_executable(test_editor_bridge tests/test_editor_bridge.c)
    target_link_libraries(test_editor_bridge PRIVATE hyr_editor_bridge)
    if(MSVC)
        target_compile_options(test_editor_bridge PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(test_editor_bridge PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
        )
    endif()
    add_test(NAME hyr-editor-bridge COMMAND test_editor_bridge)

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
install(TARGETS hyr_editor_bridge
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(DIRECTORY include/hyr/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr)
