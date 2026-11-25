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

### Running Perft Tests & Game Modes

ChessEngine supports both graphical and command-line interfaces for playing games and running performance tests:

- **Launch GUI (Human vs Human, Human vs AI, AI vs AI)**:
  ```powershell
  .\build\Release\ChessEngine.exe
  ```
  *(You can also click **"Run Perft Tests (Console)"** directly from the GUI main menu).*

- **Run Perft Performance Tests via CLI**:
  ```powershell
  # Run all standard perft performance tests to default depth (5)
  .\build\Release\ChessEngine.exe --perft

  # Run all standard perft performance tests to a custom depth (e.g., depth 3)
  .\build\Release\ChessEngine.exe --perft 3
  ```

- **Run Perft on a Custom FEN**:
  ```powershell
  .\build\Release\ChessEngine.exe --fen "8/2p5/3p3r/KP6/5p1k/8/4P1P1/R7 b - - 3 2" 3
  ```

### Baseline Perft Benchmarks (Release Build)

To track performance improvements across future optimizations (e.g., transposition tables, move ordering, bitboards), the baseline perft benchmark scores (running up to depth 4 across all 6 standard positions plus depth 5 for position 1 and 3) are recorded below:

| Position | FEN / Description | Depth 1 | Depth 2 | Depth 3 | Depth 4 | Depth 5 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **1** | Starting Position | 20 (0.0s) | 400 (0.003s) | 8,902 (0.08s) | 197,281 (1.94s) | 4,865,609 (64.1s) |
| **2** | Kiwipete Position | 48 (0.0s) | 2,039 (0.04s) | 97,862 (1.88s) | 4,085,603 (83.7s) | *Skipped (>10M)* |
| **3** | Endgame Position | 14 (0.0s) | 191 (0.001s) | 2,812 (0.02s) | 43,238 (0.31s) | 674,624 (4.94s) |
| **4** | Position 4 (Complex) | 6 (0.0s) | 264 (0.004s) | 9,467 (0.17s) | 422,333 (8.06s) | *Skipped (>10M)* |
| **5** | Position 5 (Check/Pin) | 44 (0.0s) | 1,486 (0.03s) | 62,379 (1.23s) | 2,103,487 (37.9s) | *Skipped (>10M)* |
| **6** | Position 6 (Middlegame) | 46 (0.0s) | 2,079 (0.04s) | 89,890 (1.84s) | 3,894,594 (74.6s) | *Skipped (>10M)* |

* **Total Nodes Searched (Depths 1-4 + Pos 1-3 Depth 5)**: `16,564,718` nodes
* **Total Benchmark Time**: `280.88` seconds
* **Average Speed**: `~58,974` nodes per second (NPS)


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
