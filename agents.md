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

- **Language**: C++
- **Build System**: Microsoft Visual Studio Solution (`.sln`) and Project (`.vcxproj`) using MSBuild (`v143` toolset).
- **Platform**: Windows (`win32` / `x64`).
- **Testing**: Built-in Performance/Perft testing suite (`PerfTest.cpp`).

### Build & Run Commands
Since this is a Visual Studio C++ project on Windows, **never chain build and run in an unconditioned command sequence** (to prevent running stale executables if MSBuild fails with an LNK1104 file-locking error). 

Instead, follow this strict safe build-and-run sequence:

1. **Terminate any lingering instances**:
   ```powershell
   Get-Process -Name "*ChessEngine*" -ErrorAction SilentlyContinue | Stop-Process -Force
   ```

2. **Build Solution (and assert exit code / success)**:
   ```powershell
   & "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" ChessEngine.sln /p:Configuration=Release /p:Platform=x64
   ```
   *(Verify that the build output explicitly states `0 Error(s)` before proceeding).*

3. **Run Executable only if build succeeded**:
   ```powershell
   .\x64\Release\ChessEngine.exe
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

5. **Keep `agents.md` Up to Date**:
   - Whenever an inconsistency, unexpected build hurdle, tool path issue, or outdated instruction is encountered in `agents.md`, proactively update `agents.md` to keep documentation accurate and helpful for future tasks.
