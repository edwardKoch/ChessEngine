# ChessEngine

**ChessEngine** is a custom C++ chess engine built from scratch. 

## Project Background

This project was originally developed purely by **human effort** (by Edward Koch), featuring a robust board representation, move generator, FEN parser, minimax/alpha-beta search AI (`ChessAI`), and performance testing suite (`Perft`). 

Currently, this repository serves as a playground and learning environment for exploring and mastering **agentic coding workflows** with AI coding agents (such as Cline).

---

## Project Structure & Architecture

- **`src/main.cpp`**: Entry point for launching the SFML GUI or running CLI Perft benchmarks (`--perft`, `--fen`, `--help`).
- **`src/core/ChessTypes.h`**: Core enums (`Colors`, `PieceTypes`, `Squares` in BERF layout) and shared constants.
- **`src/core/Bitboard.cpp / Bitboard.h`**: 64-bit bitboard primitives, masks, bit manipulation helpers, and debug printing.
- **`src/core/Attacks.cpp / Attacks.h`**: Precomputed attack tables for knights, kings, pawns, and sliding pieces.
- **`src/core/MoveList.h`**: Stack-allocated `MoveList` and `StateInfo` undo history struct.
- **`src/core/Board.cpp / Board.h`**: Bitboard board state representation, legal/pseudo-legal move generation, `makeMove`/`undoMove`, and incremental Zobrist key updates.
- **`src/core/Move.cpp / Move.h`**: Move encoding and decoding logic.
- **`src/core/Zobrist.h`**: Zobrist hashing key tables and initialization.
- **`src/core/TranspositionTable.cpp / TranspositionTable.h`**: 16-byte cache-aligned `TTEntry` hash table with packed moves and mate-score normalization.
- **`src/core/ChessAI.cpp / ChessAI.h`**: Negamax / Alpha-Beta search AI, Quiescence search, MVV-LVA capture ordering, and static evaluation (`EvaluationTypes.h`, `PieceSquareTables.inc`).
- **`src/core/Fen.cpp / Fen.h`**: FEN string import and export.
- **`src/core/Game.cpp / Game.h`**: Game loop management and user interaction.
- **`src/core/Logger.cpp / Logger.h`**: Logging utilities.
- **`src/ui/ChessGraphics.cpp / ChessGraphics.h`**: Graphical interface rendering / display utilities.
- **`src/tests/PerfTest.cpp / PerfTest.h`**: Performance (`perft`) testing suite validating move generator correctness and node counts against standard chess positions.
- **`src/tests/unit/`**: Catch2 v3 unit test suite (`TestBitboards.cpp`, `TestBoardState.cpp`, `TestFen.cpp`, `TestMoveGen.cpp`, `TestSearch.cpp`, `TestTT.cpp`, `TestZobrist.cpp`).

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
   - SFML 2.6.1 and Catch2 v3.5.2 (automatically fetched via CMake `FetchContent`, or SFML via vcpkg / system package manager)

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

4. **Run Executables**:
   - **Windows**: `.\build\Release\ChessEngine.exe` and `.\build\Release\ChessEngineTests.exe`
   - **Linux/macOS**: `./build/ChessEngine` and `./build/ChessEngineTests`

### Running Unit Tests, Perft Benchmarks & Game Modes

ChessEngine supports unit testing via Catch2, graphical gameplay, and command-line Perft benchmarking:

- **Run Catch2 Unit Tests (`ChessEngineTests`)**:
  ```powershell
  # Run all 7 unit test suites (98 assertions)
  .\build\Release\ChessEngineTests.exe
  ```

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

As part of our agentic workflow roadmap (see [plan.md](plan.md)), foundational bitboard move generation, incremental Zobrist hashing, the 16-byte `TranspositionTable`, Catch2 unit tests (`TestBitboards`, `TestBoardState`, `TestFen`, `TestMoveGen`, `TestSearch`, `TestTT`, `TestZobrist`), and initial `ChessAI` negamax/quiescence fixes are complete. The following enhancements remain planned:

1. **Search & AI Optimizations**:
   * **Iterative Deepening, PVS, NMP, LMR & TT Integration**: Wire the already-implemented `TranspositionTable` and `Board::getZobristKey()` into `ChessAI`, add `makeNullMove`/`undoNullMove` to `Board`, and upgrade `negamax` to Iterative Deepening with Principal Variation Search (PVS), Null Move Pruning (NMP), Late Move Reductions (LMR), and Killer/History move ordering.

2. **Advanced Evaluation & Heuristics**:
   * **Tapered Evaluation (`Evaluation.h/.cpp`)**: Replace static evaluation and the remaining `ChessAI::calculateProtectionScore()` stub with phased middlegame/endgame PeSTO-style piece-square tables and smooth phase interpolation (`Evaluation::evaluate`).
   * **Pawn Structure, Bishop Pair & Rook Open Files**: Add bitboard-based scoring for doubled/isolated/passed pawns, bishop pair bonuses, and open/semi-open rook files.

3. **Performance & Parallel Search**:
   * **Lazy SMP Multithreaded Search (`SearchPool`)**: Upgrade root parallelism in `ChessAI::getBestMove()` to a persistent `SearchPool` with worker threads sharing a lockless `TranspositionTable`.

4. **Testing, Benchmarking & Tooling**:
   * **Evaluation Unit Tests (`TestEval.cpp`)**: Add Catch2 unit tests covering tapered evaluation and positional scoring terms.
   * **UCI Protocol Support**: Universal Chess Interface (UCI) protocol support (`--uci`) for seamless integration with external chess GUIs (Arena, CuteChess, Lichess bot, etc.).
   * **Automated Regression CI**: Add a GitHub Actions workflow (`.github/workflows/ci.yml`) to build on Linux/Windows and run `ChessEngineTests` and `ChessEngine --perft 4` on every commit.
