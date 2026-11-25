# ChessEngine

**ChessEngine** is a custom C++ chess engine built from scratch. 

## Project Background

This project was originally developed purely by **human effort** (by Edward Koch), featuring a robust board representation, move generator, FEN parser, minimax/alpha-beta search AI (`ChessAI`), and performance testing suite (`Perft`). 

Currently, this repository serves as a playground and learning environment for exploring and mastering **agentic coding workflows** with AI coding agents (such as Cline).

---

## Project Structure & Architecture

- **`main.cpp`**: Entry point for running games or performance benchmarking.
- **`Board.cpp / Board.h`**: Core board state representation, move generation, execution, and validation.
- **`Move.cpp / Move.h`**: Move encoding and decoding logic.
- **`ChessAI.cpp / ChessAI.h`**: Minimax / Alpha-Beta search AI, move ordering, and evaluation functions.
- **`Fen.cpp / Fen.h`**: FEN string import and export.
- **`PerfTest.cpp / PerfTest.h`**: Performance (`perft`) testing suite validating move generator correctness and node counts against standard chess positions.
- **`Game.cpp / Game.h`**: Game loop management and user interaction.
- **`ChessGraphics.cpp / ChessGraphics.h`**: Graphical interface rendering / display utilities.

---

## Build & Run Instructions

**ChessEngine** uses **CMake** as its primary cross-platform build system.

### Build & Run Using CMake (Recommended)

1. **Prerequisites**:
   - CMake (v3.20+)
   - C++17 Compiler (MSVC, GCC, or Clang)
   - SFML library (installed via vcpkg or system package manager)

2. **Build using PowerShell (Windows)**:
   ```powershell
   .\build.ps1
   ```

3. **Build using Bash (Linux / macOS)**:
   ```bash
   ./build.sh
   ```

4. **Run Executable**:
   - Windows: `.\build\Release\ChessEngine.exe`
   - Linux/macOS: `./build/ChessEngine`


---

## Future Improvements

As part of our agentic workflow roadmap, we plan to implement the following enhancements:

1. **Search & AI Optimizations**:
   * **Transposition Table (Hash Table)**: Implement Zobrist hashing and a transposition table to cache evaluated positions and avoid redundant subtree searches.
   * **Iterative Deepening**: Upgrade fixed-depth searches to iterative deepening to support PV-based move ordering and time management.
   * **Quiescence Search**: Extend leaf-node evaluations with quiescence search to resolve tactical capture sequences and eliminate the horizon effect.

2. **Advanced Evaluation**:
   * **Tapered Evaluation**: Phased evaluation weights transitioning smoothly between opening/middlegame and endgame phase tables.
   * **Pawn Structure & King Safety**: Advanced scoring for passed, isolated, and doubled pawns, alongside king shield protection.

3. **Testing, Benchmarking & Tooling**:
   * **High-Resolution Benchmarking**: Microsecond/millisecond timing with precise Nodes Per Second (NPS) reporting.
   * **UCI Protocol Support**: Universal Chess Interface protocol implementation to integrate with standard chess GUIs.
