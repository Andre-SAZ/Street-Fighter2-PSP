cmake_minimum_required(VERSION 3.16)

project(sf2_turbo_psp VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(PSP)
    find_package(SDL2 REQUIRED)

    add_executable(${PROJECT_NAME}
        src/main.cpp
        src/platform/video_sdl.cpp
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
else()
    message(STATUS "Host build configured (non-PSP). PSP EBOOT target skipped.")
endif()
