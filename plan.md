# ChessEngine Architectural Upgrade Plan & AI Execution Roadmap

## Executive Summary & Codebase Audit

An architectural audit of the `ChessEngine` C++ codebase reveals a functional foundation with move generation, FEN parsing, basic minimax search, and perft benchmarking. However, it suffers from severe structural flaws, memory leaks, performance bottlenecks, and architectural anti-patterns common in initial implementations.

### Primary Deficiencies Identified

1. **Memory Leaks & Heap Allocation Bloat**:
   - `Board::~Board()` in `src/core/Board.cpp` is empty, leaving heap allocations (`new Rook(...)`, `new Pawn(...)`, `new char[...]`) un-freed when board instances are destroyed.
   - Hot search paths (`ChessAI::miniMax`, `Board::clone`, `Board::getAllMoves`) dynamically allocate vectors, strings, and piece objects millions of times per second.

2. **Performance Bottlenecks & Low NPS**:
   - Baseline performance sits at **~71,875 Nodes Per Second (NPS)** on standard hardware (Depth 4 suite requires ~153 seconds for ~11 million nodes).
   - Array/Polymorphic representation (`Piece* board[64]`) results in severe cache misses, pointer chasing, and virtual function dispatch overhead during move generation.

3. **Search & Evaluation Shortcomings**:
   - Leaf evaluations suffer from the **Horizon Effect** due to missing Quiescence Search (tactical capture/check sequences are cut off arbitrarily at fixed search bounds).
   - Transposition table operations are incomplete and not integrated into a lock-free shared-memory structure for multi-threaded searches.
   - Multithreading relies on coarse root parallelism (`std::async`), creating high thread management overhead.

4. **Tooling, Testing & Protocol Deficiencies**:
   - Lack of modern unit test frameworks (e.g. Catch2 or GoogleTest) to validate move generation edge cases, checkmate detection, draw rules, and FEN parsing.
   - Missing **UCI (Universal Chess Interface)** protocol support, preventing integration with standard chess GUIs (Arena, CuteChess) and rating test suites.
   - Lack of build sanitizer configurations (`ASan`, `UBSan`), compiler warning discipline (`-Wall -Wextra` / `/W4`), automated `clang-format`, and CI integration.

---

## Target Architectural Vision

* **Board Representation**: 64-bit Bitboards (`uint64_t`) with Magic Bitboards for sliding pieces, zero dynamic heap allocations during search, and stack-allocated state tracking (`StateInfo`).
* **Search Performance Target**: **>5,000,000+ NPS** (70x+ speedup over the 71k NPS baseline) on standard perft benchmarks.
* **Search Architecture**: Iterative Deepening with dynamic time management, Lock-Free Shared Transposition Table, Quiescence Search with Delta Pruning, Principal Variation Search (PVS), Null Move Pruning (NMP), Late Move Reductions (LMR), and MVV-LVA / Killer / History move ordering.
* **Evaluation Engine**: Tapered Evaluation (Middlegame vs. Endgame weights), incremental evaluation updates, pawn structure scoring, king safety metrics, and extensible NNUE interface support.
* **Concurrency & Ecosystem**: Lazy SMP parallel search, native UCI protocol interface, Catch2 unit test suite, and GitHub Actions CI workflow.

---

## Multi-Level Upgrade Plan & Roadmaps

```
+-----------------------------------------------------------------------------------+
| LEVEL 1: Core Hygiene, Resource Management, Unit Testing & Build Tooling          |
+-----------------------------------------------------------------------------------+
                                         |
                                         v
+-----------------------------------------------------------------------------------+
| LEVEL 2: Bitboard Engine Core Refactoring (Memory & CPU Optimization)             |
+-----------------------------------------------------------------------------------+
                                         |
                                         v
+-----------------------------------------------------------------------------------+
| LEVEL 3: Advanced Search Engine Optimization & Algorithmic Integrity              |
+-----------------------------------------------------------------------------------+
                                         |
                                         v
+-----------------------------------------------------------------------------------+
| LEVEL 4: Sophisticated Evaluation Engine & Incremental State Tracking             |
+-----------------------------------------------------------------------------------+
                                         |
                                         v
+-----------------------------------------------------------------------------------+
| LEVEL 5: High-Performance Parallel Search (Lazy SMP), UCI Protocol & Tooling     |
+-----------------------------------------------------------------------------------+
```

---

### Level 1: Core Hygiene, Resource Management, Unit Testing & Build Tooling

#### Roadmap: Current State -> Target State
1. **Fix Memory Leaks & RAII**:
   - Audit `Board`, `Piece`, and related classes. Implement complete cleanup in `Board::~Board()` and transition heap pointers to stack values or `std::unique_ptr`.
   - Eliminate dynamic memory allocations on hot search paths (e.g. `Board::getAllMoves()`, `Board::clone()`).
2. **Sanitizers, Warnings & Code Formatting**:
   - Update `CMakeLists.txt` with strict compiler warnings (`-Wall -Wextra -Wpedantic` on GCC/Clang, `/W4` on MSVC) and sanitizer configurations (`-fsanitize=address,undefined`).
   - Add `.clang-format` configuration file based on modern LLVM C++ standards.
3. **Unit Testing Integration**:
   - Integrate Catch2 (v3.x) via CMake `FetchContent`.
   - Create unit test executable target (`ChessEngineTests`) covering FEN parsing, move generation edge cases, pins, checks, and game termination conditions (3-fold repetition, 50-move rule).

---

#### Detailed AI Execution Prompt for Level 1

```text
PROMPT FOR AI AGENT - LEVEL 1: CORE HYGIENE, RESOURCE MANAGEMENT & TESTING

Objective: Refactor memory management in ChessEngine to eliminate all memory leaks, modernize the build system with compiler warnings and sanitizers, and introduce a modern unit testing framework.

Scope of Work:
1. Memory Clean-Up & RAII:
   - Audit `src/core/Board.cpp`, `Board.h`, `Piece.cpp`, and piece derived classes.
   - Fix the missing destructor cleanup in `Board::~Board()` by ensuring all dynamically allocated `Piece` pointers and `charBoard` are properly deleted or converted to stack-allocated/smart-pointer constructs (`std::unique_ptr<Piece>`).
   - Eliminate dynamic memory allocations on hot search paths (e.g., inside `Board::getAllMoves()`, `Board::clone()`, `ChessAI::miniMax`). Ensure Move objects and containers do not heap allocate.

2. CMake & Tooling Enhancements:
   - Edit `CMakeLists.txt` to enable standard compiler warnings:
     * MSVC: `/W4 /WX-`
     * GCC/Clang: `-Wall -Wextra -Wpedantic -Wconversion`
   - Add CMake build options: `BUILD_TESTS` (default ON) and `ENABLE_SANITIZERS` (enables ASan and UBSan for Debug builds).
   - Create a `.clang-format` file in the project root based on LLVM style (IndentWidth: 4, ColumnLimit: 100).

3. Unit Testing Integration:
   - Use CMake `FetchContent` to download Catch2 (v3.x).
   - Create a dedicated test executable target `ChessEngineTests`.
   - Write comprehensive unit tests in `src/tests/unit/`:
     * `TestFen.cpp`: Verify FEN parsing and serialization round-trips.
     * `TestMoveGen.cpp`: Verify move generation edge cases (en-passant, promotion options, castling restrictions under check).
     * `TestBoardState.cpp`: Test checkmate, stalemate, 50-move rule, and repetition detection.

Verification Criteria:
1. Execute `build.ps1` or `build.sh` under ASan/UBSan without any leaks, warnings, or runtime memory violations.
2. Run `ChessEngineTests` and verify 100% of unit test assertions pass.
3. Verify `ChessEngine.exe --perft 3` runs without regressions.
```

### Level 2: Bitboard Engine Core Refactoring (Memory & CPU Optimization)

#### Roadmap: Current State -> Target State
1. **Bitboard Representation**:
   - Replace 8x8 `Piece*` array board representation with 64-bit Bitboards (`uint64_t`).
   - Maintain 12 piece bitboards (`WhitePawns`, `WhiteKnights`, ..., `BlackKing`) plus 3 occupancy bitboards (`WhitePieces`, `BlackPieces`, `AllPieces`).
2. **Fast Move Generation**:
   - Implement bitwise attack generation for non-sliding pieces (Pawns, Knights, Kings) using lookup tables.
   - Implement Magic Bitboards (or Hyperbola Quintessence / PEXT) for sliding piece move generation (Bishops, Rooks, Queens).
   - Replace dynamic `std::vector<Move>` with stack-allocated `MoveList` container (capacity ~256 moves with lightweight array indexing).
3. **Copy-State Optimization (`makeMove` / `undoMove`)**:
   - Implement stack-based `StateInfo` struct holding reversible board state (castling rights, en-passant square, halfmove clock, captured piece type, Zobrist key).
   - Optimize `makeMove` and `unmakeMove` to update bitboards using XOR operations without copying full board objects.

---

#### Detailed AI Execution Prompt for Level 2

```text
PROMPT FOR AI AGENT - LEVEL 2: BITBOARD CORE ENGINE REFACTORING

Objective: Convert the ChessEngine board representation and move generator from object-oriented polymorphic piece arrays to 64-bit Bitboards to achieve >5,000,000 Nodes Per Second (NPS).

Scope of Work:
1. Bitboard Primitives & Datastructures (`src/core/Bitboard.h / Bitboard.cpp`):
   - Define type alias `using Bitboard = uint64_t;`.
   - Implement fast bit manipulation inline helpers (`popcount`, `lsb` / `ctz`, `msb`, `popLsb`).
   - Define board state using 12 piece bitboards (`Bitboard pieceBB[12]`) and 2 color bitboards (`Bitboard occupancy[2]`).

2. Sliding Piece Attack Generator (`src/core/Attacks.h / Attacks.cpp`):
   - Generate or pre-compute Magic Bitboards lookup tables for Rooks and Bishops.
   - Implement efficient attack ray lookups `getBishopAttacks(Square sq, Bitboard occupancy)` and `getRookAttacks(Square sq, Bitboard occupancy)`.
   - Precompute pawn attacks, knight moves, and king moves into lookup tables initialized at startup.

3. Stack-Based Move Generation & State (`src/core/Board.h / Board.cpp`):
   - Create a `MoveList` struct with inline buffer `Move moves[256]` and `size_t count` to prevent dynamic allocations during search.
   - Implement `generateLegalMoves(MoveList& list)` using pseudo-legal bitboard generation followed by king-safety validation.
   - Design a `StateInfo` structure to record historical state changes (captured piece, castling rights, en-passant square, halfmove clock, Zobrist key).
   - Refactor `makeMove(Move move, StateInfo& state)` and `unmakeMove(Move move, StateInfo& state)` using bitwise XOR updates.

Verification Criteria:
1. Benchmark performance using `ChessEngine.exe --perft 4`. Target speed must exceed **5,000,000 NPS**.
2. All 6 standard perft positions (Perft 1 to 6 up to depth 4/5) must match exact node counts from standard chess reference targets without a single node discrepancy.
```

---

---
### Level 3: Advanced Search Engine Optimization & Algorithmic Integrity

#### Roadmap: Current State -> Target State
1. **Quiescence Search**:
   - Implement `quiescenceSearch(alpha, beta)` to evaluate non-quiet positions (captures and check escapes) until a quiet position is reached, eliminating the horizon effect.
   - Include stand-pat evaluation and Delta Pruning.
2. **Lock-Free Transposition Table**:
   - Upgrade `TranspositionTable` to use a fixed power-of-2 array size with 128-bit entries (Key, Depth, Score, Bound Flag, Best Move).
   - Implement replacement strategies (depth-preferred with age/generation counter).
3. **Iterative Deepening & Time Management**:
   - Refactor `ChessAI::getBestMove()` to run iterative deepening loop (`for depth = 1 to maxDepth`).
   - Implement hard and soft time controls based on move clocks (`wtime`, `btime`, `winc`, `binc`).
4. **Pruning & Move Ordering**:
   - Enhance move ordering: TT Move -> MVV-LVA Captures -> Killer Moves (2 slots per ply) -> History Heuristic table -> Quiet Moves.
   - Implement Null Move Pruning (NMP), Late Move Reductions (LMR), and Principal Variation Search (PVS / Alpha-Beta framework).

---

#### Detailed AI Execution Prompt for Level 3

```text
PROMPT FOR AI AGENT - LEVEL 3: ADVANCED SEARCH & TRANSPOSITION TABLE

Objective: Implement modern chess search algorithms (Iterative Deepening, Quiescence Search, Lock-Free Transposition Table, PVS, NMP, LMR) in `ChessAI.cpp` to dramatically improve search depth and tactical strength.

Scope of Work:
1. Quiescence Search (`src/core/ChessAI.cpp`):
   - Implement `int quiescenceSearch(int alpha, int beta, Depth depth)`:
     * Evaluate position using `evaluateBoard()`. If score >= beta, return beta (Stand-Pat).
     * If score > alpha, update alpha.
     * Generate ONLY capture moves using MVV-LVA move ordering.
     * Apply Delta Pruning: if stand-pat + captured piece value + safety margin < alpha, skip capture branch.

2. Transposition Table Integration (`src/core/TranspositionTable.h / .cpp`):
   - Refactor entry layout to 16 bytes: `uint64_t key`, `int16_t score`, `int16_t eval`, `uint8_t depth`, `uint8_t flag`, `Move move`.
   - Support bound types: `EXACT`, `LOWERBOUND` (Beta Cutoff), `UPPERBOUND` (Alpha Fail-Low).
   - Normalize mate scores relative to search ply (`mateInPly + ply`).

3. Search Architecture & Pruning Heuristics (`src/core/ChessAI.cpp`):
   - Upgrade `miniMax` to Principal Variation Search (PVS):
     * First move searched with full window `[alpha, beta]`.
     * Subsequent moves searched with zero window `[alpha, alpha + 1]`. If re-search needed, run full window.
   - Add Null Move Pruning (NMP): if not in check and material > threshold, make null move with depth reduction `R = 2 + depth / 4`.
   - Add Late Move Reductions (LMR): reduce depth for quiet moves searched late in the move ordering list.
   - Add Move Ordering heuristics: TT Move, MVV-LVA table, Killer Move table (`Move killerMoves[MaxPly][2]`), History Table (`int history[2][64][64]`).

4. Iterative Deepening & Time Management:
   - Implement `iterativeDeepening(Board& board, TimeConfig config)`:
     * Search depth 1, 2, 3... until time allocated expires or target depth reached.
     * Maintain Principal Variation (PV) array.

Verification Criteria:
1. Verify search solves tactical puzzles (e.g., mate-in-3/mate-in-4 positions) in <100ms.
2. Confirm zero search deadlocks, infinite loops, or illegal PV moves output by `ChessAI`.
```

---

### Level 4: Sophisticated Evaluation Engine & Incremental State Tracking

#### Roadmap: Current State -> Target State
1. **Tapered Evaluation**:
   - Divide evaluation into Middlegame (MG) and Endgame (EG) phases based on non-pawn piece material.
   - Interpolate evaluations smoothly: `Score = (MG * phase + EG * (24 - phase)) / 24`.
2. **Positional Factors**:
   - **Pawn Structure**: Passed pawns, isolated pawns, doubled pawns, pawn phalanx, backward pawns.
   - **King Safety**: Pawn shield evaluation, open file penalties near king, enemy attack zone calculations.
   - **Piece Coordination**: Rooks on open/semi-open files, rook on 7th rank, bishop pair bonus, knight outposts on weak squares.
3. **Incremental Updates**:
   - Incrementally update PSQT and material terms inside `makeMove` / `unmakeMove` to avoid recalculating scores from scratch at leaf nodes.

---

#### Detailed AI Execution Prompt for Level 4

```text
PROMPT FOR AI AGENT - LEVEL 4: EVALUATION ENGINE & INCREMENTAL TRACKING

Objective: Replace basic material/PSQT evaluation with a Tapered Evaluation engine supporting pawn structure, king safety, piece coordination, and incremental score tracking.

Scope of Work:
1. Tapered Evaluation Infrastructure (`src/core/Evaluation.h / Evaluation.cpp`):
   - Define `Score` struct with Middlegame and Endgame int components: `struct Score { int mg; int eg; };`.
   - Define piece values and piece-square tables (PSQT) for MG and EG phases.
   - Implement game phase calculation: `Phase` value calculated based on remaining Knights (1), Bishops (1), Rooks (2), Queens (4).

2. Feature Evaluation Terms:
   - **Pawn Structure**:
     * Passed pawns: Bonus scales by rank in MG and EG.
     * Isolated pawns: Penalty if no friendly pawns on adjacent files.
     * Doubled/Backward pawns: Penalty.
   - **King Safety**:
     * Pawn shield score in opening/middlegame.
     * Penalty for semi-open or open files adjacent to king square.
   - **Piece Activity**:
     * Bishop pair bonus.
     * Rooks on open/semi-open files.
     * Knights on outpost squares guarded by pawns.

3. Incremental State Updates:
   - Update `StateInfo` to maintain accumulated positional `Score`.
   - Update `makeMove` / `unmakeMove` to adjust piece placement scores incrementally rather than recomputing the full evaluation at leaf nodes.

Verification Criteria:
1. Test position evaluations for standard positional benchmarks (e.g., passed pawn advantages, bishop pair endgame wins).
2. Measure leaf node evaluation time; ensure evaluation execution accounts for <15% of total search time.
```

---

### Level 5: High-Performance Parallel Search (Lazy SMP), UCI Protocol & Ecosystem Tooling

#### Roadmap: Current State -> Target State
1. **Lazy SMP Multithreading**:
   - Replace root dynamic task splitting (`std::async`) with **Lazy SMP**.
   - Spawn $N$ worker threads running iterative deepening concurrently while sharing the lock-free Transposition Table.
   - Introduce subtle search variations (e.g., slight depth/move ordering tweaks per helper thread) to maximize TT diversity and speedup.
2. **UCI Protocol Implementation**:
   - Implement `UCIHandler` class reading `stdin` and responding to UCI commands:
     * `uci` -> output engine details and options.
     * `isready` -> output `readyok`.
     * `ucinewgame` -> reset board and transposition table state.
     * `position [startpos | fen <string>] [moves ...]`.
     * `go [wtime <ms>] [btime <ms>] [winc <ms>] [binc <ms>] [depth <d>] [movetime <ms>] [infinite]`.
     * `stop` -> abort search immediately and print best move.
3. **CI/CD Pipeline & Benchmarking**:
   - Set up GitHub Actions workflow (`.github/workflows/ci.yml`) to compile under GCC, Clang, MSVC and execute unit tests and Perft regression suites automatically.

---

#### Detailed AI Execution Prompt for Level 5

```text
PROMPT FOR AI AGENT - LEVEL 5: LAZY SMP, UCI PROTOCOL & CI INFRASTRUCTURE

Objective: Upgrade multithreading to Lazy SMP, implement standard UCI protocol, and set up continuous integration pipelines.

Scope of Work:
1. Lazy SMP Integration (`src/core/SearchPool.h / SearchPool.cpp`):
   - Refactor `ChessAI` to manage a pool of worker threads.
   - All worker threads search the same root position into the shared lock-free Transposition Table.
   - Main thread handles time management, signals `stop` flag to worker threads, and reports standard UCI progress: `info depth <d> score cp <eval> nodes <n> nps <nps> pv <moves>`.

2. UCI Interface Handler (`src/core/UCI.h / UCI.cpp`):
   - Implement main loop reading commands line-by-line from standard input (`std::cin`).
   - Support commands: `uci`, `isready`, `setoption`, `ucinewgame`, `position`, `go`, `stop`, `quit`.
   - Allow command-line invocation `ChessEngine.exe --uci` or defaulting to UCI mode when non-interactive inputs are detected.

3. Automated CI Pipeline (`.github/workflows/ci.yml`):
   - Create GitHub Actions pipeline supporting matrices for Windows (`MSVC`), Ubuntu (`GCC`/`Clang`), and macOS (`AppleClang`).
   - Steps: Build CMake project, run Catch2 Unit Tests, run `--perft 4` regression checks.

Verification Criteria:
1. Engine connects seamlessly to external Chess GUIs (Arena, CuteChess, Lichess GUI).
2. Multi-threaded scaling: Test with 1, 2, 4, 8 threads on `--perft` / search and verify near-linear speedup in depth reach.
3. CI workflow succeeds across all matrix target platforms.
```


