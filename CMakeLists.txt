cmake_minimum_required(VERSION 3.16)

project(tic-tac-toe
    VERSION 1.0.0
    DESCRIPTION "Classic Tic-Tac-Toe with console and SFML frontends"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Every executable from every configuration lands in one builds/ directory. Linux and
# Windows binaries differ by the .exe suffix, so several targets can coexist there.
# The $<0:> suffix keeps multi-config generators (Visual Studio) from appending a
# per-config subdirectory.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/builds/$<0:>)

option(TICTACTOE_FETCH_SFML
    "Download and build SFML from source instead of using an installed copy" OFF)
option(TICTACTOE_WINDOWS_CONSOLE
    "Keep a console attached to the Windows graphical build, for debugging" OFF)

# Tests are on by default for a top-level build, but never when cross-compiling:
# the binaries would not run on the build machine anyway.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND NOT CMAKE_CROSSCOMPILING)
    set(TICTACTOE_TESTS_DEFAULT ON)
else()
    set(TICTACTOE_TESTS_DEFAULT OFF)
endif()

option(TICTACTOE_BUILD_TESTS
    "Build the unit tests for the game logic" ${TICTACTOE_TESTS_DEFAULT})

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
if(TICTACTOE_FETCH_SFML)
    include(FetchContent)

    # Audio and network modules are unused and would drag in OpenAL/FLAC/Vorbis
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    # Static SFML keeps the result a single self-contained executable
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.0.2
        GIT_SHALLOW TRUE
    )

    message(STATUS "Fetching SFML 3.0.2 from source")
    FetchContent_MakeAvailable(SFML)

    set(SFML_FOUND TRUE)
    set(SFML_VERSION "3.0.2 (fetched)")
else()
    find_package(SFML 3 COMPONENTS Graphics Window System QUIET)
endif()

if(SFML_FOUND)
    # Compile the font into the binary so the executable is self-contained
    set(EMBEDDED_FONT ${CMAKE_CURRENT_BINARY_DIR}/generated/josefin_sans_regular_ttf.cpp)

    add_custom_command(
        OUTPUT ${EMBEDDED_FONT}
        COMMAND ${CMAKE_COMMAND}
            -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/assets/JosefinSans-Regular.ttf
            -DOUTPUT=${EMBEDDED_FONT}
            -DSYMBOL=josefin_sans_regular_ttf
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_asset.cmake
        DEPENDS
            ${CMAKE_CURRENT_SOURCE_DIR}/assets/JosefinSans-Regular.ttf
            ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_asset.cmake
        COMMENT "Embedding JosefinSans-Regular.ttf into the executable"
        VERBATIM
    )

    add_executable(tic-tac-toe src/app/game.cpp ${EMBEDDED_FONT})
    target_link_libraries(tic-tac-toe PRIVATE
        tictactoe-core
        SFML::Graphics
        SFML::Window
        SFML::System
    )

    if(WIN32)
        # SFML::Main maps main() onto WinMain so the game can run without a
        # console window attached to it. Turn TICTACTOE_WINDOWS_CONSOLE on to keep
        # the console attached, which is the only way to see stderr diagnostics.
        target_link_libraries(tic-tac-toe PRIVATE SFML::Main)
        if(NOT TICTACTOE_WINDOWS_CONSOLE)
            set_target_properties(tic-tac-toe PROPERTIES WIN32_EXECUTABLE TRUE)
        endif()
    endif()

    if(MINGW)
        # Ship one executable instead of requiring libgcc/libstdc++ DLLs beside it
        target_link_options(tic-tac-toe PRIVATE
            -static -static-libgcc -static-libstdc++)
        target_link_options(tic-tac-toe-console PRIVATE
            -static -static-libgcc -static-libstdc++)
    endif()

    message(STATUS "SFML ${SFML_VERSION} found - building graphical target 'tic-tac-toe'")
else()
    message(WARNING
        "SFML 3 not found - skipping graphical target 'tic-tac-toe'. "
        "Install it and re-run CMake, pointing CMake at it if needed: "
        "cmake -B build -DCMAKE_PREFIX_PATH=<sfml-prefix>. "
        "The console target 'tic-tac-toe-console' is unaffected."
    )
endif()

# --- Tests -------------------------------------------------------------------
# Cover tictactoe-core only: the frontends are thin and need a window or a tty.
if(TICTACTOE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
