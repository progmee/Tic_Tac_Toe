# Tic-Tac-Toe

![Tic-Tac-Toe banner with a pixel-art board of X and O marks](assets/preview/banner.png)

Classic Tic-Tac-Toe written in C++ with a strict separation between game logic and user interface, which lets the same rules drive either a terminal session or an SFML window.

The logic is compiled once as the `tictactoe-core` static library and depends on neither SFML nor iostream, so a frontend is just a `main()` written against `Board` and `AI`. Everything a binary needs is linked into it — including the font — so each executable runs on its own, from any directory.

## Targets

| CMake target | Binary | Notes |
|---|---|---|
| `tic-tac-toe` | `builds/tic-tac-toe` | SFML window, mouse input, needs SFML 3 at build time |
| `tic-tac-toe-console` | `builds/tic-tac-toe-console` | Terminal frontend, no third-party dependency at all |

Both land in `builds/` regardless of platform; Linux and Windows binaries differ by the `.exe` suffix and coexist there.

## Project Structure

```text
Tic_Tac_Toe/
├── assets
│   ├── preview
│   │   └── banner.png
│   └── JosefinSans-Regular.ttf
├── cmake
│   ├── embed_asset.cmake
│   └── toolchain-mingw-w64.cmake
├── include
│   ├── ai.hpp
│   ├── board.hpp
│   └── embedded_assets.hpp
├── src
│   ├── app
│   │   ├── console.cpp
│   │   └── game.cpp
│   └── core
│       ├── ai.cpp
│       └── board.cpp
├── tests
│   ├── ai_test.cpp
│   ├── board_test.cpp
│   ├── main.cpp
│   └── support.hpp
└── CMakeLists.txt
```

## Directory Overview

- **`include/`**: Public headers of the game logic. `board.hpp` owns the 3x3 grid, move application, and win detection, along with the `Board::PlayerType` enum every other file speaks in; `ai.hpp` declares the opponent; `embedded_assets.hpp` declares the asset bytes the build generates. The directory is exposed through `target_include_directories(... PUBLIC)`, so headers are reached as `<board.hpp>` rather than by relative path.
- **`src/core/`**: Implementation of that logic. `ai.cpp` holds the whole opponent: it takes a winning move when one exists, blocks yours when it does not, and otherwise plays a random free cell — each candidate probed by temporarily marking the cell and asking the board who won.
- **`src/app/`**: Entry points, one per interface. Each is a self-contained `Game` class with its own `main()`; they are never linked together, which is why both declare a class of that name.
  - **`console.cpp`**: Terminal frontend. Lets you pick X or O and parses `LETTER` + `DIGIT` coordinates.
  - **`game.cpp`**: SFML frontend. The marks are pixel art: `cross_sprite` and `circle_sprite` describe them as rows of `#` and `.`, and `draw_sprite` paints one square per `#`. Mouse pixels are mapped to cells by `get_virtual_position`.
- **`tests/`**: Unit tests for `tictactoe-core`, written with doctest and registered with CTest. `support.hpp` holds the helpers that build a board from three rows of `X`, `O` and `.` characters, so a test case reads like the position it describes.
- **`cmake/`**: Build tooling. `toolchain-mingw-w64.cmake` targets `x86_64-w64-mingw32` for Windows cross-builds, and `embed_asset.cmake` turns a binary file into a C++ translation unit.
- **`assets/`**: Static resources — the font that gets compiled into the binary, and README previews under `preview/`.
- **`builds/`**: Every executable, plus the per-platform CMake trees in `builds/linux` and `builds/windows`. Entirely gitignored.

### Coordinate convention

The public API and the storage layout disagree on axis order, and mixing them up transposes the board silently:

| Context | Order |
|---|---|
| `Board::do_turn(x, y, type)`, `is_free_coordinates`, `is_win_coordinate` | column first, then row |
| The `grid` member itself | `grid[y][x]` — row first |
| Console input, e.g. `b2` | letter is the row, digit is the column |

The win patterns in `board.cpp` are written as `{x, y}` pairs and dereferenced as `grid[pattern[i][1]][pattern[i][0]]` for exactly this reason.

### Asset embedding

`cmake/embed_asset.cmake` reads a file with `file(READ ... HEX)` and writes a translation unit defining its bytes, requiring no external tool such as `xxd`. The build generates one for the font, `embedded_assets.hpp` declares it, and `game.cpp` calls `openFromMemory`.

In practice: **nothing is read from disk at run time**, which is what makes a bare executable — notably a bare `.exe` — sufficient. Adding another asset means one more `add_custom_command` invoking that script plus a declaration in the header; reintroducing a runtime file load would break the guarantee.

## Usage

```bash
# Configure and build everything (drop -G Ninja to use Makefiles)
cmake -B builds/linux -G Ninja
cmake --build builds/linux

# Build a single target — useful when SFML is absent
cmake --build builds/linux --target tic-tac-toe-console

# Point CMake at an SFML outside the default search paths
cmake -B builds/linux -DCMAKE_PREFIX_PATH=<sfml-prefix>

# Play
./builds/tic-tac-toe           # graphical
./builds/tic-tac-toe-console   # terminal
```

When SFML is not found CMake prints a warning, skips the graphical target, and still builds the console one — a configure warning about SFML is not a failure.

### Tests

The game logic is covered by [doctest](https://github.com/doctest/doctest), fetched automatically at configure time. The frontends are not tested — they are thin and need a window or a tty.

```bash
# The suite is built by default; run it through CTest
ctest --test-dir builds/linux --output-on-failure

# Or run the binary directly, which takes doctest's own flags
./builds/linux/tests/tictactoe-tests
./builds/linux/tests/tictactoe-tests --test-case="*blocks*"
```

Tests are enabled by default for a top-level build and disabled when cross-compiling, since those binaries cannot run on the build machine. `-DTICTACTOE_BUILD_TESTS=OFF` skips them — and the doctest download with them.

Expectations about the AI are checked over repeated runs: it picks at random among equally good cells and its generator cannot be seeded from outside, so the tests assert properties — that the chosen cell wins, or blocks — rather than one exact cell.

### Cross-compiling for Windows

```bash
# Toolchain from a throwaway shell on Nix
nix-shell -p pkgsCross.mingwW64.buildPackages.gcc cmake ninja git

cmake -B builds/windows -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw-w64.cmake \
    -DTICTACTOE_FETCH_SFML=ON \
    -DCMAKE_BUILD_TYPE=Release
cmake --build builds/windows
```

`TICTACTOE_FETCH_SFML=ON` switches SFML acquisition from `find_package` to FetchContent, which clones SFML 3.0.2 and builds it statically with the audio and network modules off. Use it wherever no SFML install exists — Windows cross-builds and native MSVC alike. The first configure needs network access and a few minutes.

The resulting `builds/tic-tac-toe.exe` imports only Windows system DLLs: SFML and the C++ runtime are linked statically and the font is compiled in, so nothing ships beside it. Being a GUI-subsystem binary it has no console and discards `stderr`; add `-DTICTACTOE_WINDOWS_CONSOLE=ON` to keep one attached while debugging.

### Adding things

- **A frontend**: a new `main()` under `src/app/` written against `Board` and `AI` only, plus an `add_executable` and a `target_link_libraries(... tictactoe-core)` pair in `CMakeLists.txt`.
- **An asset**: a file under `assets/`, an `add_custom_command` invoking `cmake/embed_asset.cmake` for it, and an `extern` declaration in `include/embedded_assets.hpp`.
- **Game rules**: in `src/core/` only. Mutate the grid exclusively through `do_turn` — `is_full` counts turns rather than scanning the board, and `get_grid` hands out a copy.
- **A test**: a `TEST_CASE` in `tests/board_test.cpp` or `tests/ai_test.cpp`; both files are already compiled into the suite, and CTest picks up new cases on the next configure.

## Prerequisites

- CMake 3.16+ and a C++17 compiler.
- **SFML 3.0+**, for the graphical frontend only.

The graphical frontend uses the SFML 3 API and does **not** compile against SFML 2, which renamed and retyped most of what it touches. Several distributions still ship 2.6.x as `libsfml-dev`, so check the version before installing:

```bash
# Ubuntu 25.04+
sudo apt update
sudo apt install libsfml-dev

# Nix / NixOS
nix-shell -p sfml cmake ninja
```

Alternatively, skip the system package entirely and build SFML from source with `-DTICTACTOE_FETCH_SFML=ON`.

## License

See [LICENSE](LICENSE).
