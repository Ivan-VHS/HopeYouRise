cmake_minimum_required(VERSION 3.16)

project(HopeYouRiseEngine VERSION 0.5.0 LANGUAGES C)

include(CTest)
include(GNUInstallDirs)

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
    src/scene.c
    src/rollback.c
    src/replay.c
    src/techniques.c
    src/texture_import.c
)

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
    if(UNIX)
        target_link_libraries(hyr PUBLIC m)
    endif()
endif()

if(HYR_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(hyr PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(hyr PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(test_hyr tests/test_hyr.c)
    add_executable(test_render_plus tests/test_render_plus.c)
    add_executable(test_techniques tests/test_techniques.c)
    add_executable(test_hyr_systems tests/test_hyr_systems.c)
    add_executable(test_hyr_texture tests/test_hyr_texture.c)
    add_executable(test_hyr_replay tests/test_hyr_replay.c)

    target_link_libraries(test_hyr PRIVATE hyr)
    target_link_libraries(test_render_plus PRIVATE hyr)
    target_link_libraries(test_techniques PRIVATE hyr)
    target_link_libraries(test_hyr_systems PRIVATE hyr)
    target_link_libraries(test_hyr_texture PRIVATE hyr)
    target_link_libraries(test_hyr_replay PRIVATE hyr)

    if(MSVC)
        target_compile_options(test_hyr PRIVATE /W4 /UNDEBUG)
        target_compile_options(test_render_plus PRIVATE /W4 /UNDEBUG)
        target_compile_options(test_techniques PRIVATE /W4 /UNDEBUG)
        target_compile_options(test_hyr_systems PRIVATE /W4 /UNDEBUG)
        target_compile_options(test_hyr_texture PRIVATE /W4 /UNDEBUG)
        target_compile_options(test_hyr_replay PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(test_hyr PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        target_compile_options(test_render_plus PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        target_compile_options(test_techniques PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        target_compile_options(test_hyr_systems PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        target_compile_options(test_hyr_texture PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        target_compile_options(test_hyr_replay PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()

    add_test(NAME hyr-test_hyr COMMAND test_hyr)
    add_test(NAME hyr-test_render_plus COMMAND test_render_plus)
    add_test(NAME hyr-test_techniques COMMAND test_techniques)
    add_test(NAME hyr-test_hyr_systems COMMAND test_hyr_systems)
    add_test(NAME hyr-test_hyr_texture COMMAND test_hyr_texture)
    add_test(NAME hyr-test_hyr_replay COMMAND test_hyr_replay)
endif()

install(TARGETS hyr ARCHIVE DESTINATION lib)
install(DIRECTORY include/hyr/ DESTINATION include/hyr)