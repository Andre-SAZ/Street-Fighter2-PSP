cmake_minimum_required(VERSION 3.16)

project(sf2_turbo_psp VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Platform-independent deterministic combat core (zero SDL2 / PSP dependencies).
add_library(sf2_core STATIC
    src/core/simulation.cpp
)

target_include_directories(sf2_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_options(sf2_core PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -fno-exceptions
    -fno-rtti
)

if(PSP)
    find_package(SDL2 REQUIRED)

    add_executable(${PROJECT_NAME}
        src/main.cpp
        src/platform/video_sdl.cpp
        src/platform/input_psp.cpp
        src/render/debug_renderer.cpp
    )

    target_include_directories(${PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    target_compile_options(${PROJECT_NAME} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -fno-exceptions
        -fno-rtti
    )

    target_link_libraries(${PROJECT_NAME} PRIVATE
        sf2_core
        SDL2::SDL2main
        SDL2::SDL2
    )

    create_pbp_file(
        TARGET ${PROJECT_NAME}
        ICON_PATH NULL
        BACKGROUND_PATH NULL
        PREVIEW_PATH NULL
        TITLE "SF2 Turbo PSP"
        VERSION 01.00
    )

    add_custom_target(deploy
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/scripts/deploy_usb.sh" "${CMAKE_CURRENT_BINARY_DIR}/EBOOT.PBP"
        DEPENDS ${PROJECT_NAME}
        USES_TERMINAL
        COMMENT "Deploying EBOOT.PBP to PSP Memory Stick over USB..."
    )
else()
    enable_testing()
    add_executable(sf2_core_tests
        tests/core_tests.cpp
    )
    target_link_libraries(sf2_core_tests PRIVATE sf2_core)
    target_compile_options(sf2_core_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME sf2_core_tests COMMAND sf2_core_tests)
endif()
