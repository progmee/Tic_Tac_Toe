# Tic-Tac-Toe (C++ / SFML)

A clean implementation of the classic Tic-Tac-Toe game built in C++. The core design principle of this project is a strict separation between **game logic** and **user interface**, allowing the game to run seamlessly in either a traditional console mode or a graphical SFML mode.

## Features

* **Decoupled Architecture:** Core game rules and state management are fully separated from the rendering layer — the logic depends on neither SFML nor iostream.
* **Dual Interface Modes:**
  * **Graphical Mode:** Built using **SFML 3** (Simple and Fast Multimedia Library) for a clean visual experience.
  * **Console Mode:** Play directly inside your terminal using text-based input/output.
* **Simple AI:** The opponent takes a winning move when one exists, blocks yours when it does not, and otherwise plays at random.
* **Self-contained binaries:** Libraries and the font are linked into the executable, so a single file runs on its own.
* **Modern C++:** C++17, built with CMake, and cross-compilable to Windows.

## Project Structure

* `include/` — Public headers of the game logic (`board.hpp`, `ai.hpp`, `embedded_assets.hpp`).
* `src/core/` — Game logic implementation: board state, rules validation, and the AI.
* `src/app/` — Entry points: `console.cpp` (terminal) and `game.cpp` (SFML).
* `cmake/` — MinGW-w64 toolchain file and the asset-embedding script.
* `assets/` — Font sources, compiled into the binary at build time.
* `builds/` — All executables, plus the per-platform CMake trees.
* `.vscode/` — Workspace and editor configurations.

## Getting Started

### Prerequisites

* CMake 3.16+ and a C++17 compiler.
* **SFML 3.0+** — only for the graphical mode; the console mode needs nothing extra.

The graphical frontend uses the SFML 3 API and does **not** compile against SFML 2.
Note that some distributions still ship 2.6.x as `libsfml-dev`, so check the version:

```bash
# Ubuntu 25.04+
sudo apt update
sudo apt install libsfml-dev

# Nix / NixOS
nix-shell -p sfml cmake ninja
```

If SFML lives outside the default search paths, point CMake at it:

```bash
cmake -B builds/linux -DCMAKE_PREFIX_PATH=<sfml-prefix>
```

### Building

Every executable, for every platform, is written to `builds/`. The CMake trees live in
subdirectories of it, so the repository root stays clean.

```bash
cmake -B builds/linux -G Ninja
cmake --build builds/linux
```

Drop `-G Ninja` to use Makefiles instead.

| Target                 | Binary                        | Needs SFML |
| ---------------------- | ----------------------------- | ---------- |
| `tic-tac-toe`          | `builds/tic-tac-toe`          | yes        |
| `tic-tac-toe-console`  | `builds/tic-tac-toe-console`  | no         |

When SFML is not found, CMake prints a warning and skips the graphical target —
the console frontend still builds. To build a single target:

```bash
cmake --build builds/linux --target tic-tac-toe-console
```

### Running

```bash
./builds/tic-tac-toe           # graphical
./builds/tic-tac-toe-console   # terminal
```

The font is compiled into the executable, so the binaries read nothing from disk and
can be run from any directory.

In the console frontend, coordinates are entered as `LETTER` + `DIGIT`, where the
letter selects the row and the digit selects the column (for example `b2`).

## Windows build

`TICTACTOE_FETCH_SFML=ON` makes CMake download and statically build SFML itself, so
nothing has to be installed beforehand. Combined with the bundled MinGW-w64 toolchain
file this cross-compiles Windows binaries from Linux:

```bash
cmake -B builds/windows -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw-w64.cmake \
    -DTICTACTOE_FETCH_SFML=ON \
    -DCMAKE_BUILD_TYPE=Release
cmake --build builds/windows
```

On Nix the toolchain comes from a throwaway shell:

```bash
nix-shell -p pkgsCross.mingwW64.buildPackages.gcc cmake ninja git
```

The result is `builds/tic-tac-toe.exe` and `builds/tic-tac-toe-console.exe`. Both are
**fully self-contained single files**: SFML and the C++ runtime are linked statically,
the font is compiled in, and the only imports are Windows system DLLs. Nothing needs to
be shipped or copied beside the `.exe`.

The same options work for a native build with MSVC on Windows; `-DTICTACTOE_FETCH_SFML=ON`
keeps it free of any manual SFML setup.

The graphical build is a GUI-subsystem binary, so it has no console and `stderr` goes
nowhere. Add `-DTICTACTOE_WINDOWS_CONSOLE=ON` to keep a console attached for debugging.

## License

Released under the MIT License. See [LICENSE](LICENSE) for details.
