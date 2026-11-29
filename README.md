# ChessEngine

**ChessEngine** is a custom C++ chess engine built from scratch. 

## Project Background

This project was originally developed purely by **human effort** (by Edward Koch), featuring a robust board representation, move generator, FEN parser, minimax/alpha-beta search AI (`ChessAI`), and performance testing suite (`Perft`). 

Currently, this repository serves as a playground and learning environment for exploring and mastering **agentic coding workflows** with AI coding agents (such as Cline).

---

## Project Structure & Architecture

- **`main.cpp`**: Entry point for running games or performance benchmarking.
- **`src/core/Board.cpp / Board.h`**: Core board state representation, move generation, execution, and validation.
- **`src/core/Move.cpp / Move.h`**: Move encoding and decoding logic.
- **`src/core/ChessAI.cpp / ChessAI.h`**: Minimax / Alpha-Beta search AI, move ordering, and evaluation functions.
- **`src/core/Fen.cpp / Fen.h`**: FEN string import and export.
- **`src/tests/PerfTest.cpp / PerfTest.h`**: Performance (`perft`) testing suite validating move generator correctness and node counts against standard chess positions.
- **`src/core/Game.cpp / Game.h`**: Game loop management and user interaction.
- **`src/ui/ChessGraphics.cpp / ChessGraphics.h`**: Graphical interface rendering / display utilities.

---

## Build Optimizations

- **`FETCHCONTENT_FULLY_DISCONNECTED`**: Automatically enabled when external dependencies are already populated in `_deps`, avoiding unnecessary network checks and re-configurations during CMake configure steps.
- **`-CleanApp` (`build.ps1 -CleanApp`)**: Selectively cleans application object directories and executables (`ChessEngine` & `ChessEngineTests`) without triggering build system checks, re-downloads, or re-compilations of external dependencies (SFML & Catch2).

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
   # Standard build (incremental build of the application and dependencies)
   .\build.ps1

   # Clean and rebuild only the application targets (ChessEngine & ChessEngineTests) without rebuilding SFML/Catch2 dependencies
   .\build.ps1 -CleanApp

   # Completely wipe the build directory and rebuild everything from scratch
   .\build.ps1 -Clean
   ```

3. **Build using Bash (Linux / macOS)**:
   ```bash
   # Standard build
   ./build.sh

   # Clean and rebuild only application targets
   ./build.sh --clean-app

   # Completely wipe build directory
   ./build.sh --clean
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

### Current Perft Benchmarks (Release Build)

To track performance improvements across optimizations (bitboard board representation, bitboard `makeMove`/`undoMove`), the full perft benchmark scores (running up to depth 5 across all 6 standard positions — the Gold Standard suite) are recorded below:

| Position | FEN / Description | Depth 1 | Depth 2 | Depth 3 | Depth 4 | Depth 5 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **1** | Starting Position | 20 (0.000s) | 400 (0.000s) | 8,902 (0.005s) | 197,281 (0.124s) | 4,865,609 (2.920s) |
| **2** | Kiwipete Position | 48 (0.000s) | 2,039 (0.001s) | 97,862 (0.049s) | 4,085,603 (2.103s) | 193,690,690 (100.876s) |
| **3** | Endgame Position | 14 (0.000s) | 191 (0.000s) | 2,812 (0.001s) | 43,238 (0.028s) | 674,624 (0.427s) |
| **4** | Position 4 (Complex) | 6 (0.000s) | 264 (0.000s) | 9,467 (0.007s) | 422,333 (0.259s) | 15,833,292 (8.379s) |
| **5** | Position 5 (Check/Pin) | 44 (0.000s) | 1,486 (0.000s) | 62,379 (0.030s) | 2,103,487 (1.126s) | 89,941,194 (45.257s) |
| **6** | Position 6 (Middlegame) | 46 (0.000s) | 2,079 (0.001s) | 89,890 (0.048s) | 3,894,594 (1.968s) | 164,075,551 (91.713s) |

* **Total Nodes Searched (Full Depth 5 Gold Standard Suite)**: `480,105,445` nodes
* **Total Benchmark Time**: `255.322` seconds
* **Average Speed**: `1,880,391` nodes per second (NPS) *(up from `71,875` NPS baseline)*


---

## Future Improvements

As part of our agentic workflow roadmap, we methodically inspect the codebase and plan the following comprehensive enhancements and future improvements:

1. **Search & AI Optimizations**:
   * **Transposition Table (Hash Table)**: Implement Zobrist hashing and a transposition table to cache evaluated positions, track node types (exact, lower bound, upper bound), and avoid redundant subtree searches.
   * **Iterative Deepening**: Upgrade fixed-depth searches to iterative deepening with time management and principal variation (PV) collection, feeding move ordering heuristics (killer moves, history heuristic) for deeper searches.
   * **Quiescence Search**: Extend leaf-node evaluations with quiescence search to evaluate captures and tactical sequences, thereby eliminating the horizon effect.
   * **Advanced Move Ordering**: Sort moves using Principal Variation (PV) table, Hash move from Transposition Table, MVV-LVA (Most Valuable Victim - Least Valuable Aggressor) for captures, and killer moves.

2. **Advanced Evaluation & Heuristics**:
   * **Tapered Evaluation**: Phased evaluation weights transitioning smoothly between opening/middlegame and endgame phase tables based on remaining material.
   * **Pawn Structure & King Safety**: Advanced scoring for passed, isolated, and doubled pawns, open files for rooks, and king shelter/pawn storm metrics.
   * **Complete Protection Score**: Fully implement friendly piece protection and attack/defense evaluation (`ChessAI::calculateProtectionScore()`).

3. **Performance & Architecture Refactoring**:
   * **Bitboard Board Representation**: Explore upgrading or augmenting array-based board representation with 64-bit bitboards for blazing-fast parallel sliding piece attacks and move generation.
   * **Multi-threaded Search (SMP - Approach 1: Root Parallelism)**: Implement parallel alpha-beta search at the root using C++ threads (`std::thread` / `std::async`).
     * *Architectural Plan*:
       1. **Move Partitioning**: Generate and order root moves in `ChessAI::getBestMove()`.
       2. **Thread Isolation**: Provide each worker thread with a cloned or FEN-initialized independent `Board` instance to avoid mutex contention on mutable board state arrays (`Board::board`, `moveHistory`, etc.).
       3. **Subtree Evaluation**: Execute `miniMax()` on respective root move subtrees in parallel across available CPU cores (`std::hardware_concurrency()`).
       4. **Result Aggregation**: Gather evaluations and principal variations from all worker threads at the root, picking the absolute best move.

4. **Testing, Benchmarking & Tooling**:
   * **High-Resolution Benchmarking**: Microsecond/millisecond timing with precise Nodes Per Second (NPS) reporting and comparative benchmarks.
   * **UCI Protocol Support**: Universal Chess Interface (UCI) protocol support for seamless integration with external chess GUIs (Arena, CuteChess, Lichess bot, etc.).
   * **Automated Regression CI**: Add automated test workflows to run `perft` checks on every commit.
