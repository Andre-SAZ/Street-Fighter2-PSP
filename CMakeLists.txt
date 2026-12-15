cmake_minimum_required(VERSION 3.16)

project(sf2_turbo_psp VERSION 0.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Platform-independent deterministic combat core, CPU AI, Rollback Netcode & World Tour data/map logic (zero SDL2 / PSP deps).
add_library(sf2_core STATIC
    src/core/simulation.cpp
    src/ai/cpu_ai.cpp
    src/net/rollback.cpp
    src/world/master_db.cpp
    src/world/avatar.cpp
    src/world/tilemap.cpp
    src/world/world_save.cpp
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
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2_IMAGE REQUIRED SDL2_image)
    pkg_check_modules(SDL2_MIXER REQUIRED SDL2_mixer)

    add_executable(${PROJECT_NAME}
        src/main.cpp
        src/platform/video_sdl.cpp
        src/platform/audio_sdl.cpp
        src/platform/input_psp.cpp
        src/render/asset_manager.cpp
        src/render/debug_renderer.cpp
        src/render/menu_renderer.cpp
        src/render/sprite_renderer.cpp
        src/world/world_update.cpp
        src/world/world_render.cpp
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
        ${SDL2_IMAGE_STATIC_LIBRARIES}
        ${SDL2_MIXER_STATIC_LIBRARIES}
        SDL2::SDL2main
        SDL2::SDL2
    )

    create_pbp_file(
        TARGET ${PROJECT_NAME}
        ICON_PATH "${CMAKE_CURRENT_SOURCE_DIR}/assets/xmb/icon0.png"
        BACKGROUND_PATH "${CMAKE_CURRENT_SOURCE_DIR}/assets/xmb/pic1.png"
        PREVIEW_PATH NULL
        TITLE "SF2 Turbo PSP"
        VERSION 01.00
    )

    # Mirror assets/ beside build_psp/EBOOT.PBP so PPSSPP finds them immediately.
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "${CMAKE_CURRENT_BINARY_DIR}/assets"
        COMMENT "Copying assets/ into build_psp/assets..."
    )

    add_custom_target(deploy
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/scripts/deploy_usb.sh"
            "${CMAKE_CURRENT_BINARY_DIR}/EBOOT.PBP"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        DEPENDS ${PROJECT_NAME}
        USES_TERMINAL
        COMMENT "Deploying EBOOT.PBP and assets/ to PSP Memory Stick over USB..."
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
