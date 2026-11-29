# agents.md - AI Coding Agent Guide for ChessEngine

Welcome to the **ChessEngine** repository! This document serves as the primary guide for AI coding agents (and human developers) working on this codebase.

---

## 1. Project Overview

**ChessEngine** is a custom C++ chess engine built from scratch. It features:
- A robust board representation and move generator.
- FEN (Forsyth-Edwards Notation) string parsing and generation.
- A minimax/alpha-beta search AI (`ChessAI`).
- Performance testing capabilities (`Perft` testing against standard positions).
- Console and graphics/game loop interfaces (`Game`, `ChessGraphics`).

---

## 2. Tech Stack & Build Environment

- **Language**: C++17
- **Build System**: **CMake** (Cross-platform build system for Windows, Linux, macOS)
- **Dependencies**: **SFML** (Graphics, Window, System) managed via CMake / vcpkg or system packages.
- **Platform**: Cross-platform (`win32`, `x64`, Linux, macOS).
- **Testing**: Built-in Performance/Perft testing suite (`PerfTest.cpp`).

## Build Optimizations

- **`FETCHCONTENT_FULLY_DISCONNECTED`**: Automatically enabled when external dependencies are already populated in `_deps`, avoiding unnecessary network checks and re-configurations during CMake configure steps.
- **`-CleanApp` (`build.ps1 -CleanApp`)**: Selectively cleans application object directories and executables (`ChessEngine` & `ChessEngineTests`) without triggering build system checks, re-downloads, or re-compilations of external dependencies (SFML & Catch2).

---

### Build & Run Commands

```powershell
# Windows PowerShell
Set-ExecutionPolicy Bypass -Scope Process
.\build.ps1

# Linux / macOS Bash
./build.sh
```

### Usage Options

- **GUI Mode**:
  ```powershell
  # Launch graphical user interface
  .\build\Release\ChessEngine.exe
  ```
- **CLI Perft Benchmarking**:
  ```powershell
  # Run all standard perft performance tests and exit
  .\build\Release\ChessEngine.exe --perft

  # Run all standard perft performance tests up to a custom depth (e.g. depth 2)
  .\build\Release\ChessEngine.exe --perft 2

  # Run perft on a custom FEN string to a specific depth
  .\build\Release\ChessEngine.exe --fen "8/2p5/3p3r/KP6/5p1k/8/4P1P1/R7 b - - 3 2" 3
  ```
- **GUI Perft Button**:
  - Alternatively, launch the GUI (`.\build\Release\ChessEngine.exe`), click the **"Run Perft Tests (Console)"** button on the main menu, and view benchmark output in the console.


---

## 3. Codebase Architecture & Key Files

- **`main.cpp`**: Entry point. Configures and starts games or performance tests (`Perft`).
- **`src/core/Board.cpp / Board.h`**: Core chess board state representation, move execution, validation, and board state queries.
- **`src/core/Move.cpp / Move.h`**: Move encoding, decoding, and representation.
- **`src/core/ChessAI.cpp / ChessAI.h`**: Search algorithms (Alpha-Beta, Minimax) and evaluation logic.
- **`src/core/Game.cpp / Game.h`**: Game loop management, turn handling, user interaction.
- **`src/core/Fen.cpp / Fen.h`**: FEN import/export for game states.
- **`src/tests/PerfTest.cpp / PerfTest.h`**: Performance tests (`perft`) validating move generator correctness and node counts against standard chess positions.
- **Piece Classes**:
  - `src/pieces/Piece.cpp / Piece.h` (Base class)
  - `src/pieces/Pawn`, `Knight`, `Bishop`, `Rook`, `Queen`, `King`
  - `src/pieces/SlidingPiece` (Helper for sliding piece move generation)
- **`src/ui/ChessGraphics.cpp / ChessGraphics.h`**: Graphical rendering / display utilities.
- **`src/core/Logger.cpp / Logger.h`**: Logging utilities.

---

## 5. Regression Testing & Verification Criteria

To ensure zero regressions across code changes, any future modifications to board state, move generation, piece movement, or build configuration must satisfy the following strict regression testing criteria before being considered complete:

1. **Perft Move Generation Correctness (`PerfTest::runAllPerft()`)**:
   - For intermediate development, run perft tests up to depth 3 (`.\build\Release\ChessEngine.exe --perft 3`) to verify move generator correctness while keeping feedback loops fast.
   - At the **end of a session** or before finalizing major changes, you must execute the full "Gold Standard" benchmark: `.\build\Release\ChessEngine.exe --perft` (depths 1–5 across all 6 standard positions). All standard positions must output **`PASSED`** with exact matching node counts.
   - Zero node count discrepancies or test failures are allowed.

2. **Graphical User Interface (GUI) Verification**:
   - The SFML graphical interface (`src/ui/ChessGraphics` / `src/core/Game`) must compile cleanly and run successfully.
   - A human developer (or agent verification check) must ensure the graphical window launches, renders the main menu correctly (`Chess!`, `Human vs Human`, `Human vs Computer`, `Computer vs Computer`), and allows interactive gameplay without rendering or event handling crashes.

3. **Portable Build Verification**:
   - Changes must compile cleanly using CMake across the portable build scripts (`build.ps1` or `build.sh`) without relying on hardcoded machine-specific toolpaths.

4. **Documentation Maintenance & Code Commenting**:
    - Whenever new features, CLI arguments, build options, or workflow changes are implemented, corresponding updates must always be made to `README.md` and `agents.md` as a standard part of task completion.
    - All code written or modified must be thoroughly and clearly commented, explaining intent, logic, and algorithmic details.
    - Any existing comments affected by code modifications must be updated, corrected, or expanded to accurately reflect new implementation details and prevent outdated comments.

5. **Performance Tracking & Optimization Principle**:
   - Changes must either improve the codebase (cleaner architecture, bug fixes) or enhance performance (higher nodes-per-second / reduced node search times).
   - Any refactoring or optimization to move generation or search must be benchmarked using `ChessEngine.exe --perft` (our **full depth 5 gold standard**) at the end of a session to ensure performance baseline alignment against the documented NPS in `README.md`.
   - Every regression run must report and verify the average Nodes Per Second (NPS) summary metric to ensure continuous performance improvements and prevent search slowdowns.
   - Zero correctness regressions are permitted; any change that degrades performance or alters expected perft node counts without justification must be reverted or refined.

