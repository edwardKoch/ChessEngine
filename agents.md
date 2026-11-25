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

## 4. Guidelines for AI Agents

1. **Adhere to C++ Conventions**:
   - Maintain the existing naming conventions (CamelCase for classes/methods, camelCase or snake_case for local variables/members).
   - Use header guards or `#pragma once` consistently (matching existing files).
   - Avoid memory leaks; manage resources cleanly using RAII.

2. **Preserve Move Generation Correctness**:
   - Chess move generators require absolute correctness. Any modification to `Board`, `Move`, or piece logic must be verified using **Perft tests** (`PerfTest::runAllPerft()`) to ensure zero regressions in node counts.

3. **Compilation & Verification**:
   - Always verify your changes compile cleanly without warnings or errors using MSBuild.
   - Run tests or executable code whenever possible to validate behavior.

4. **Code Completeness**:
   - Provide complete, functional C++ code without omissions, placeholders, or pseudo-code unless explicitly requested.

5. **Token Optimization & Context Management**:
   - **Avoid Full File Inspection**: Never read entire large source files (`Board.cpp`, `ChessAI.cpp`, `ChessGraphics.cpp`, etc.) unless absolutely necessary.
   - **Use Targeted Line Ranges**: When reading files with `read_files`, specify precise `start_line` and `end_line` bounds around the target code region.
   - **Leverage Code Searches**: Use `search_codebase` to find specific function definitions, symbols, or patterns rather than opening multiple files.
   - **Keep Terminal Outputs Concise**: Avoid piping verbose build logs, cache directories, or full perft divide traces into the context window.
   - **Targeted Debugging**: Inspect and edit only the specific files and functions directly related to the task at hand.

6. **Keep `agents.md` Up to Date**:
   - Whenever an inconsistency, unexpected build hurdle, tool path issue, or outdated instruction is encountered in `agents.md`, proactively update `agents.md` to keep documentation accurate and helpful for future tasks.
