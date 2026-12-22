# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build & Run

CMake drives the build. **Every executable from every platform goes to `builds/`**
(`CMAKE_RUNTIME_OUTPUT_DIRECTORY` points at `${CMAKE_SOURCE_DIR}/builds`), and the CMake
trees are subdirectories of it: `builds/linux`, `builds/windows`. The whole of `builds/`
is gitignored; do not create build directories in the repository root.

```bash
cmake -B builds/linux -G Ninja   # add -G Ninja: make is unavailable on this dev machine
cmake --build builds/linux
```

| Target                | Binary                       | Needs SFML |
| --------------------- | ---------------------------- | ---------- |
| `tic-tac-toe`         | `builds/tic-tac-toe`         | yes        |
| `tic-tac-toe-console` | `builds/tic-tac-toe-console` | no         |

SFML 3 is an **optional** dependency: `find_package(SFML 3 ... QUIET)` guards the graphical
target, so when SFML is missing CMake emits a warning, skips `tic-tac-toe`, and still
builds `tic-tac-toe-console`. Don't "fix" a configure run that warns about SFML unless
the graphical frontend is what you are working on.

On this dev machine (NixOS, WSL2) SFML is in the Nix store but not linked into a profile,
so configuring needs an explicit prefix:

```bash
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH=/nix/store/vc5lb5kkzsrsx50jfgakfpjvmc7xydyw-sfml-3.0.2
```

That store hash is machine-specific — re-derive it (`ls -d /nix/store/*sfml*`) rather than
trusting it, and never hardcode it into `CMakeLists.txt`.

Build one target with `cmake --build build --target <name>`. `.vscode/tasks.json` wraps
these as Build All / Build Game / Build Console; `.vscode/launch.json` has gdb configs
for both binaries.

No linter is configured.

### Tests

```bash
ctest --test-dir builds/linux --output-on-failure
./builds/linux/tests/tictactoe-tests --test-case="*blocks*"   # doctest flags
```

doctest is fetched at configure time and the suite covers `tictactoe-core` only.
`TICTACTOE_BUILD_TESTS` defaults to ON for a top-level build and OFF when
`CMAKE_CROSSCOMPILING` is set, so the Windows build neither downloads doctest nor
produces unrunnable test binaries. The test executable deliberately stays in the build
tree rather than `builds/`, which holds shippable artifacts.

`tests/support.hpp` builds a board from three rows of `X`, `O` and `.` characters —
prefer it over a sequence of `do_turn` calls so a case reads like the position it
describes. The AI's generator cannot be seeded from outside, so its tests assert
properties (the played cell wins, or blocks) over `REPEATS` runs instead of naming one
exact cell; keep that shape when adding AI cases.

### Windows cross-build

```bash
nix-shell -p pkgsCross.mingwW64.buildPackages.gcc cmake ninja git --run '
  cmake -B builds/windows -G Ninja \
      -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw-w64.cmake \
      -DTICTACTOE_FETCH_SFML=ON -DCMAKE_BUILD_TYPE=Release
  cmake --build builds/windows'
```

`TICTACTOE_FETCH_SFML=ON` switches SFML acquisition from `find_package` to FetchContent,
which clones SFML 3.0.2 and builds it statically (audio/network modules disabled). Use it
for any target where no SFML install exists — Windows cross-builds and MSVC alike. The
first configure needs network access and a few minutes; later builds reuse `_deps/`.

Both `.exe` files are fully self-contained: SFML and the C++ runtime are linked
statically, the font is compiled in, and the only imports are Windows system DLLs.
Nothing ships next to them — a bare `.exe` runs.

The graphical Windows binary is GUI-subsystem, so `stderr` is discarded. Pass
`-DTICTACTOE_WINDOWS_CONSOLE=ON` to keep a console attached when diagnosing a startup
problem — without it a failing binary looks like a silent instant exit.

Windows binaries can be verified from WSL: copy them somewhere under `/mnt/c` (cmd.exe
refuses UNC working directories) and launch them through `/mnt/c/Windows/System32/cmd.exe /c`.

## Layout

```
include/             Public headers (board.hpp, ai.hpp, embedded_assets.hpp)
src/core/            Game logic implementation — no SFML, no iostream
src/app/             Entry points: console.cpp, game.cpp
tests/               doctest suite for the core, plus support.hpp helpers
cmake/               MinGW toolchain file, embed_asset.cmake
assets/              Font sources, compiled into the binary at build time
builds/              All executables + per-platform CMake trees (gitignored)
```

Headers are reached as `#include <board.hpp>` — `include/` is exposed through
`target_include_directories(tictactoe-core PUBLIC ...)`, so every consumer of the core
library gets it. Never use relative `../` includes.

## Architecture

Two independent executables share one logic core, built as the `tictactoe-core` static
library. Each frontend is a self-contained `Game` class with its own `main()`:

- `board.hpp` / `src/core/board.cpp` — `Board`: the 3x3 grid, move application, win detection, free-cell enumeration. Owns `Board::PlayerType { None, X, O }`, the enum every other file speaks in.
- `ai.hpp` / `src/core/ai.cpp` — `AI`: holds a `Board&` reference plus its own `PlayerType`. One-ply heuristic in `do_turn()`: win if possible → else block opponent's win → else random free cell. Both "win" and "block" reuse `find_win_coordinates()`, which probes each free cell via `Board::is_win_coordinate()` (that method temporarily writes the mark, calls `get_winner()`, then reverts).
- `src/app/game.cpp` — SFML frontend. No image assets: the marks are pixel art declared as `cross_sprite`/`circle_sprite`, rows of `#` and `.` that `draw_sprite()` paints one `RectangleShape` per `#`. The palette is sampled from `assets/preview/banner.png`; keep new colours consistent with it. The board draws as nine cells over a cleared background, so the gaps between them form both the separators and the outer frame — there is no separate grid-drawing pass. Mouse pixels are mapped to cells by `get_virtual_position()`, which returns `(-1, -1)` only for out-of-window positions and otherwise clamps, so separators and the frame belong to the cell they follow rather than being dead zones.
- `src/app/console.cpp` — terminal frontend. Lets the player pick X or O (X always moves first, so the turn order in `run()` branches on that choice) and parses `LETTER + DIGIT` input.

The core has no SFML or iostream dependency; adding a frontend means writing a new
`main`/`Game` against `Board` + `AI`, then adding an `add_executable` + `target_link_libraries(... tictactoe-core)`
pair in `CMakeLists.txt`.

## Conventions and gotchas

- **Coordinate order is `(x, y)` in the API but `grid[y][x]` in storage.** `Board::do_turn(x, y, type)`, `is_free_coordinates(x, y)`, and `is_win_coordinate(x, y, type)` all take column-then-row; internally they index `grid[y][x]`. The `get_winner()` win patterns in `board.cpp` are written as `{x, y}` pairs and dereferenced as `grid[pattern[i][1]][pattern[i][0]]` for that reason. Getting this backwards transposes the board silently.
- In the console frontend the **letter is the row (y)** and the **digit is the column (x)** — `parse_coordinates()` returns `{x, y}` from input in the opposite textual order.
- `Board::is_full()` relies on the internal `turns` counter, not a grid scan, so the grid must only ever be mutated through `do_turn()` — and anything that clears the grid must clear `turns` too, which is what `reset()` does.
- `get_grid()` returns a **copy**; frontends cannot mutate the board through it.
- The font is **compiled into the executable**, not read from disk. `cmake/embed_asset.cmake` turns `assets/JosefinSans-Regular.ttf` into a generated `.cpp` defining `assets::josefin_sans_regular_ttf[]`, declared in `include/embedded_assets.hpp`, and `game.cpp` calls `font.openFromMemory(...)`. Adding another asset means another `add_custom_command` invoking that script plus a declaration in the header — do not reintroduce runtime file loading, it would break the single-file guarantee.
- This targets **SFML 3** (`sf::VideoMode(sf::Vector2u)`, `font.openFromFile`, `pollEvent()` returning `std::optional<sf::Event>`, `event.is<sf::Event::Closed>()`, `setPosition({x, y})`, `sf::degrees(...)`, `bounds.position`/`bounds.size`). It will **not** compile against SFML 2 — do not "restore" the 2.x spellings. `find_package(SFML 3 COMPONENTS Graphics Window System)` matches only 3.x, since SFML 2 used lowercase components and `sfml-graphics` targets.
- `sf::Text` has no default constructor in SFML 3, so `draw_game_over()` builds it as `sf::Text text(font, string, size)` after the string is decided.
- Both frontends declare a class named `Game`; they are never linked together, so the duplicate name is intentional.
- Style in existing code: `snake_case` for functions and variables, Doxygen `@brief` comments on public methods declared in headers, `using namespace std;`/`sf;` at frontend top level (the core stays fully qualified).
