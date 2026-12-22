cmake_minimum_required(VERSION 3.16)

project(tic-tac-toe
    VERSION 1.0.0
    DESCRIPTION "Classic Tic-Tac-Toe with console and SFML frontends"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Put every binary in the top level of the build directory, next to the copied assets
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# --- Game logic (frontend agnostic: no SFML, no iostream) --------------------
add_library(tictactoe-core STATIC
    src/core/board.cpp
    src/core/ai.cpp
)

target_include_directories(tictactoe-core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# --- Console frontend --------------------------------------------------------
add_executable(tic-tac-toe-console src/app/console.cpp)
target_link_libraries(tic-tac-toe-console PRIVATE tictactoe-core)

# --- SFML frontend -----------------------------------------------------------
# Optional: the console frontend builds fine without SFML installed.
# SFML 3 renamed the components (Graphics/Window/System) and exports namespaced
# targets (SFML::Graphics), so this does NOT accept SFML 2.
find_package(SFML 3 COMPONENTS Graphics Window System QUIET)

if(SFML_FOUND)
    add_executable(tic-tac-toe src/app/game.cpp)
    target_link_libraries(tic-tac-toe PRIVATE
        tictactoe-core
        SFML::Graphics
        SFML::Window
        SFML::System
    )

    # game.cpp loads the font through a path relative to the working directory,
    # so mirror assets/ next to the binary to allow running from the build dir too
    add_custom_command(TARGET tic-tac-toe POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:tic-tac-toe>/assets
        COMMENT "Copying assets next to the tic-tac-toe binary"
    )

    message(STATUS "SFML ${SFML_VERSION} found - building graphical target 'tic-tac-toe'")
else()
    message(WARNING
        "SFML 3 not found - skipping graphical target 'tic-tac-toe'. "
        "Install it and re-run CMake, pointing CMake at it if needed: "
        "cmake -B build -DCMAKE_PREFIX_PATH=<sfml-prefix>. "
        "The console target 'tic-tac-toe-console' is unaffected."
    )
endif()
