# agents.md - AI Coding Agent Guide for ChessEngine

Welcome to the **ChessEngine** repository! This document serves as the primary guide for AI coding agents (and human developers) working on this codebase.

---

## 1. Project Overview

**ChessEngine** is a custom C++17 chess engine built from scratch. It features:
- A bitboard-based board representation and legal move generator (`Board`, `Bitboard`, `Attacks`, `MoveList`).
- Incremental Zobrist hashing (`Zobrist`) and a 16-byte cache-aligned `TranspositionTable`.
- FEN (Forsyth-Edwards Notation) string parsing and generation (`Fen`).
- A Negamax / Alpha-Beta search AI with Quiescence search and MVV-LVA capture ordering (`ChessAI`).
- Catch2 unit test suite (`ChessEngineTests`) and Perft benchmarking suite (`PerfTest`).
- Console and SFML graphical game loop interfaces (`Game`, `ChessGraphics`).

---

## 2. Tech Stack & Build Environment

- **Language**: C++17 (compiled with `/W4` on MSVC, `-Wall -Wextra -Wpedantic` on GCC/Clang; optional `-DENABLE_SANITIZERS=ON` for ASan/UBSan on GCC/Clang)
- **Build System**: **CMake** (v3.20+, cross-platform for Windows, Linux, macOS)
- **Dependencies**: **SFML 2.6.1** (Graphics, Window, System) and **Catch2 v3.5.2** (unit testing), managed via CMake `FetchContent` (with optional vcpkg/system package support for SFML).
- **Platform**: Cross-platform (`win32`, `x64`, Linux, macOS).
- **Testing**: Catch2 unit test suite (`ChessEngineTests`) and built-in Performance/Perft benchmarking suite (`PerfTest`).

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
- **Unit Tests (Catch2)**:
  ```powershell
  # Run all unit tests
  .\build\Release\ChessEngineTests.exe
  ```
- **CLI Perft Benchmarking**:
  ```powershell
  # Run all standard perft performance tests and exit
  .\build\Release\ChessEngine.exe --perft

  # Run all standard perft performance tests up to a custom depth (e.g. depth 3)
  .\build\Release\ChessEngine.exe --perft 3

  # Run perft on a custom FEN string to a specific depth
  .\build\Release\ChessEngine.exe --fen "8/2p5/3p3r/KP6/5p1k/8/4P1P1/R7 b - - 3 2" 3

  # Display CLI help
  .\build\Release\ChessEngine.exe --help
  ```
- **GUI Perft Button**:
  - Alternatively, launch the GUI (`.\build\Release\ChessEngine.exe`), click the **"Run Perft Tests (Console)"** button on the main menu, and view benchmark output in the console.


---

## 3. Codebase Architecture & Key Files

- **`src/main.cpp`**: Entry point. Parses CLI flags (`--perft`, `--fen`, `--help`) or launches the SFML `Game` loop.
- **`src/core/ChessTypes.h`**: Core enums (`Colors`, `PieceTypes`, `Squares` in BERF layout) and shared constants.
- **`src/core/Bitboard.cpp / Bitboard.h`**: 64-bit bitboard helpers (`popLSB`, `countSetBits`, masks, printing).
- **`src/core/Attacks.cpp / Attacks.h`**: Precomputed attack tables for knights, kings, pawns, and sliding pieces (`Attacks::initAttacks()`).
- **`src/core/MoveList.h`**: Stack-allocated `MoveList` and `StateInfo` undo history struct.
- **`src/core/Board.cpp / Board.h`**: Bitboard board state (`pieceBB`, `colorBB`, `stateHistory`, `currentState`), legal/pseudo-legal move generation, `makeMove`/`undoMove`, and incremental Zobrist key updates.
- **`src/core/Move.cpp / Move.h`**: Move encoding, decoding, and representation.
- **`src/core/Zobrist.h`**: Zobrist hashing key tables and `Zobrist::init()`.
- **`src/core/TranspositionTable.cpp / TranspositionTable.h`**: 16-byte cache-aligned `TTEntry`, `packMove`/`unpackMove`, bitmask indexing, and mate-score normalization.
- **`src/core/ChessAI.cpp / ChessAI.h`**: Negamax / Alpha-Beta search, Quiescence search, MVV-LVA capture ordering, and static evaluation (`EvaluationTypes.h`, `PieceSquareTables.inc`).
- **`src/core/Game.cpp / Game.h`**: Game loop management, turn handling, user interaction.
- **`src/core/Fen.cpp / Fen.h`**: FEN import/export for game states.
- **`src/core/Logger.cpp / Logger.h`**: Logging utilities.
- **`src/ui/ChessGraphics.cpp / ChessGraphics.h`**: SFML graphical rendering / display utilities.
- **`src/tests/PerfTest.cpp / PerfTest.h`**: Performance tests (`perft`) validating move generator correctness and node counts against standard chess positions.
- **`src/tests/unit/`**: Catch2 unit test suite (`TestBitboards.cpp`, `TestBoardState.cpp`, `TestFen.cpp`, `TestMoveGen.cpp`, `TestSearch.cpp`, `TestTT.cpp`, `TestZobrist.cpp`).
- *Note*: `src/pieces/` contains legacy OOP piece classes that are **no longer compiled or included** in `CMakeLists.txt`. Do not reintroduce `src/pieces/*` into the build or `#include` them.

---

## 4. Repository Guardrails & Conventions

- **Square Indexing (BERF)**: Big-Endian Rank-File layout where `A8 = 0, B8 = 1, ..., H8 = 7`, `A1 = 56, ..., H1 = 63`, and `INVALID = 64` (`src/core/ChessTypes.h`).
- **Bitboard Layout & Enums**: Bit `sq` is `(1ULL << sq)`. `Colors`: `WHITE = 0, BLACK = 1`. `PieceTypes`: `PAWN = 0, KNIGHT = 1, BISHOP = 2, ROOK = 3, QUEEN = 4, KING = 5, NUM_PIECES = 6`.
- **Zero Compiler Warnings**: All targets (`ChessEngine` and `ChessEngineTests`) must compile with 0 warnings under `/W4` (MSVC) and `-Wall -Wextra -Wpedantic` (GCC/Clang).
- **Formatting**: Follow `.clang-format` conventions.

---

## 5. Regression Testing & Verification Criteria

To ensure zero regressions across code changes, any future modifications to board state, move generation, search, or build configuration must satisfy the following strict regression testing criteria before being considered complete:

1. **Unit Test Suite (`ChessEngineTests`)**:
   - Run `.\build\Release\ChessEngineTests.exe` (or `./build/ChessEngineTests` on Linux/macOS) after every code change.
   - All Catch2 test cases and assertions must pass with zero failures.

2. **Perft Move Generation Correctness (`PerfTest::runAllPerft()`)**:
   - For intermediate development, run perft tests up to depth 3 (`.\build\Release\ChessEngine.exe --perft 3`) to verify move generator correctness while keeping feedback loops fast.
   - At the **end of a session** or before finalizing major changes, you must execute the full "Gold Standard" benchmark: `.\build\Release\ChessEngine.exe --perft` (depths 1–5 across all 6 standard positions). All standard positions must output **`PASSED`** with exact matching node counts.
   - Zero node count discrepancies or test failures are allowed.

3. **Graphical User Interface (GUI) Verification**:
   - The SFML graphical interface (`src/ui/ChessGraphics` / `src/core/Game`) must compile cleanly and run successfully.
   - A human developer (or agent verification check) must ensure the graphical window launches, renders the main menu correctly (`Chess!`, `Human vs Human`, `Human vs Computer`, `Computer vs Computer`), and allows interactive gameplay without rendering or event handling crashes.

4. **Portable Build Verification**:
   - Changes must compile cleanly using CMake across the portable build scripts (`build.ps1` or `build.sh`) without relying on hardcoded machine-specific toolpaths.

5. **Documentation Maintenance & Code Commenting**:
    - Whenever new features, CLI arguments, build options, or workflow changes are implemented, corresponding updates must always be made to `README.md` and `agents.md` as a standard part of task completion.
    - All code written or modified must be thoroughly and clearly commented, explaining intent, logic, and algorithmic details.
    - Any existing comments affected by code modifications must be updated, corrected, or expanded to accurately reflect new implementation details and prevent outdated comments.

6. **Performance Tracking & Optimization Principle**:
   - Changes must either improve the codebase (cleaner architecture, bug fixes) or enhance performance (higher nodes-per-second / reduced node search times).
   - Any refactoring or optimization to move generation or search must be benchmarked using `ChessEngine.exe --perft` (our **full depth 5 gold standard**) at the end of a session to ensure performance baseline alignment against the documented NPS in `README.md`.
   - Every regression run must report and verify the average Nodes Per Second (NPS) summary metric to ensure continuous performance improvements and prevent search slowdowns.
   - Zero correctness regressions are permitted; any change that degrades performance or alters expected perft node counts without justification must be reverted or refined.

