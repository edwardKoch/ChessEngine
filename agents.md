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

### Build & Run Commands

```powershell
# Windows PowerShell
.\build.ps1

# Linux / macOS Bash
./build.sh
```

---

## 3. Codebase Architecture & Key Files

- **`main.cpp`**: Entry point. Configures and starts games or performance tests (`Perft`).
- **`Board.cpp / Board.h`**: Core chess board state representation, move execution, validation, and board state queries.
- **`Move.cpp / Move.h`**: Move encoding, decoding, and representation.
- **`ChessAI.cpp / ChessAI.h`**: Search algorithms (Alpha-Beta, Minimax) and evaluation logic.
- **`Game.cpp / Game.h`**: Game loop management, turn handling, user interaction.
- **`Fen.cpp / Fen.h`**: FEN import/export for game states.
- **`PerfTest.cpp / PerfTest.h`**: Performance tests (`perft`) validating move generator correctness and node counts against standard chess positions.
- **Piece Classes**:
  - `Piece.cpp / Piece.h` (Base class)
  - `Pawn`, `Knight`, `Bishop`, `Rook`, `Queen`, `King`
  - `SlidingPiece` (Helper for sliding piece move generation)
- **`ChessGraphics.cpp / ChessGraphics.h`**: Graphical rendering / display utilities.
- **`Logger.cpp / Logger.h`**: Logging utilities.

---

## 5. Regression Testing & Verification Criteria

To ensure zero regressions across code changes, any future modifications to board state, move generation, piece movement, or build configuration must satisfy the following strict regression testing criteria before being considered complete:

1. **Perft Move Generation Correctness (`PerfTest::runAllPerft()`)**:
   - Every standard position and depth defined in `PerfTest::runAllPerft()` must execute and output **`PASSED`** with exact matching node counts against standard chess programming perft results.
   - Zero node count discrepancies or test failures are allowed.

2. **Graphical User Interface (GUI) Verification**:
   - The SFML graphical interface (`ChessGraphics` / `Game`) must compile cleanly and run successfully.
   - A human developer (or agent verification check) must ensure the graphical window launches, renders the main menu correctly (`Chess!`, `Human vs Human`, `Human vs Computer`, `Computer vs Computer`), and allows interactive gameplay without rendering or event handling crashes.

3. **Portable Build Verification**:
   - Changes must compile cleanly using CMake across the portable build scripts (`build.ps1` or `build.sh`) without relying on hardcoded machine-specific toolpaths.

