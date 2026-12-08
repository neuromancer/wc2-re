cmake_minimum_required(VERSION 3.21)

project(wc2_slint_gui VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(WC2_GAME_OBJECTS "" CACHE STRING
    "Semicolon-separated game object files for the integrated launcher")
option(WC2_GAME_SANITIZERS
    "Link the integrated executable with the development sanitizers" OFF)
find_package(PkgConfig REQUIRED)
pkg_check_modules(WC2_SDL2 REQUIRED IMPORTED_TARGET sdl2)
add_library(SDL2::SDL2 ALIAS PkgConfig::WC2_SDL2)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../../sdl2-re" sdl2-re EXCLUDE_FROM_ALL)

add_library(wc2-slint-gui STATIC
    launcher.cpp
    launcher_config.cpp
    launcher_config.h
    launcher_joystick.cpp
    launcher_joystick.h
    launcher_paths.cpp
    launcher_paths.h
    wc2_logo.h
)
set_target_properties(wc2-slint-gui PROPERTIES
    SLINT_BUNDLE_TRANSLATIONS "${CMAKE_CURRENT_SOURCE_DIR}/../../../translations"
    SLINT_TRANSLATION_DOMAIN launcher
)
sdl2_re_target_launcher(wc2-slint-gui launcher.slint)

if(MSVC)
    target_compile_options(wc2-slint-gui PRIVATE /W4)
else()
    target_compile_options(wc2-slint-gui PRIVATE -Wall -Wextra)
endif()

if(NOT WC2_GUI_OUTPUT_DIRECTORY)
    set(WC2_GUI_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
endif()
get_filename_component(
    WC2_GUI_OUTPUT_DIRECTORY
    "${WC2_GUI_OUTPUT_DIRECTORY}"
    ABSOLUTE
)
set_target_properties(wc2-slint-gui PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${WC2_GUI_OUTPUT_DIRECTORY}"
    LIBRARY_OUTPUT_DIRECTORY "${WC2_GUI_OUTPUT_DIRECTORY}"
    RUNTIME_OUTPUT_DIRECTORY "${WC2_GUI_OUTPUT_DIRECTORY}"
)
foreach(CONFIG DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set_target_properties(wc2-slint-gui PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY_${CONFIG} "${WC2_GUI_OUTPUT_DIRECTORY}"
        LIBRARY_OUTPUT_DIRECTORY_${CONFIG} "${WC2_GUI_OUTPUT_DIRECTORY}"
        RUNTIME_OUTPUT_DIRECTORY_${CONFIG} "${WC2_GUI_OUTPUT_DIRECTORY}"
    )
endforeach()
if(WIN32)
    set_target_properties(wc2-slint-gui PROPERTIES PREFIX "")
endif()

if(WC2_GAME_OBJECTS)
    # Make compiles the game while CMake carries Slint's native link closure.
    # Join the two only for the integrated launcher executable.
    foreach(WC2_GAME_OBJECT IN LISTS WC2_GAME_OBJECTS)
        if(NOT IS_ABSOLUTE "${WC2_GAME_OBJECT}")
            message(FATAL_ERROR
                "WC2_GAME_OBJECTS entries must be absolute: ${WC2_GAME_OBJECT}")
        endif()
    endforeach()
    set_source_files_properties(${WC2_GAME_OBJECTS} PROPERTIES
        EXTERNAL_OBJECT TRUE
        GENERATED TRUE
    )

    pkg_check_modules(WC2_LZO2 REQUIRED IMPORTED_TARGET lzo2)

    add_executable(wc2-modern-gui ${WC2_GAME_OBJECTS})
    set_target_properties(wc2-modern-gui PROPERTIES LINKER_LANGUAGE CXX)
    target_link_libraries(wc2-modern-gui PRIVATE
        wc2-slint-gui
        sdl2-re-graphics
        PkgConfig::WC2_LZO2
    )
    if(WC2_GAME_SANITIZERS AND NOT MSVC)
        foreach(target sdl2-re-platform sdl2-re-graphics sdl2-re-input)
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined
                -fno-sanitize=alignment -fno-omit-frame-pointer)
        endforeach()
        target_link_options(wc2-modern-gui PRIVATE
            -fsanitize=address,undefined
            -fno-sanitize=alignment
            -fno-omit-frame-pointer
        )
    endif()
    if(APPLE)
        target_link_options(wc2-modern-gui PRIVATE
            "LINKER:-dead_strip"
            "LINKER:-no_fixup_chains"
        )
    elseif(MSVC)
        target_link_options(wc2-modern-gui PRIVATE /OPT:REF)
    elseif(WIN32)
        target_link_options(wc2-modern-gui PRIVATE
            "LINKER:--gc-sections"
        )
    else()
        target_link_options(wc2-modern-gui PRIVATE
            "LINKER:--exclude-libs,ALL"
            "LINKER:--gc-sections"
        )
    endif()

    set_target_properties(wc2-modern-gui PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${WC2_GUI_OUTPUT_DIRECTORY}"
    )
    foreach(CONFIG DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
        set_target_properties(wc2-modern-gui PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_${CONFIG} "${WC2_GUI_OUTPUT_DIRECTORY}"
        )
    endforeach()
endif()
