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

* **Board Representation**: 64-bit Bitboards (`uint64_t`) with precomputed attack tables for sliding pieces, zero dynamic heap allocations during search, and stack-allocated state tracking (`StateInfo`).
* **Search Performance Target**: High-efficiency bitboard engine matching deterministic perft node counts with orders-of-magnitude NPS speedup on standard perft benchmarks.
* **Search Architecture**: Iterative Deepening with dynamic time management, Lock-Free Shared Transposition Table, Quiescence Search with Delta Pruning, Principal Variation Search (PVS), Null Move Pruning (NMP), Late Move Reductions (LMR), and MVV-LVA / Killer / History move ordering.
* **Evaluation Engine**: Tapered Evaluation (Middlegame vs. Endgame weights), incremental evaluation updates, pawn structure scoring, king safety metrics, and extensible NNUE interface support.
* **Concurrency & Ecosystem**: Lazy SMP parallel search, native UCI protocol interface, Catch2 unit test suite, and GitHub Actions CI workflow.

---

## Agent Execution Guidelines & Anti-Failure Guardrails

These execution prompts are specifically engineered for **lower-cost, less-capable AI agents**. Cheaper agents are prone to hallucinating incomplete implementations, breaking GUI dependencies, introducing silent move generation regressions, and failing on non-deterministic targets. All agents executing this roadmap must adhere to the following strict guardrails:

1. **No Throwaway Polymorphic Refactors**: Do not spend tokens turning `Piece*` into `std::unique_ptr<Piece>` hierarchies in Level 1; Level 2 completely replaces the polymorphic piece board with 64-bit bitboards. Focus Level 1 on memory cleanup and testing harnesses.
2. **Preserve GUI & Public Interfaces**: The SFML graphical interface (`src/ui/ChessGraphics` and `src/core/Game`) must never be broken. When refactoring internal representations to bitboards in Level 2, provide backward-compatible board inspection methods (`getPieceCharAt`, `getPieceTypeAt`).
3. **Deterministic Verification Oracles Only**: Do not rely on subjective speed targets (e.g., "must reach 5M NPS", which varies by machine CPU and power profile). Agents must verify correctness using exact perft node counts, puzzle FEN best moves, and Catch2 assertion suites.
4. **Concrete Signatures & No Stubs**: Every prompt must supply exact C++ structs, memory layouts, and bit-shift definitions. Agents are strictly forbidden from leaving `// TODO`, `// Implement later`, or placeholder logic.
5. **Single-Phase Execution**: Prompts must be executed sequentially (Level 1 $\to$ Level 2 $\to$ Level 3 $\to$ Level 4 $\to$ Level 5). An agent must verify compiler passing and test passing before proceeding to the next level.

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
1. **Fix Memory Leaks & RAII Hygiene**:
   - Audit `Board` and `Fen`. Implement proper cleanup in `Board::~Board()` for dynamically allocated arrays (`charBoard`) and pointers (`board[i]`).
   - Fix memory leaks in FEN parsing and serialization.
   - Note: Do NOT perform costly polymorphic refactoring of piece classes, as they will be replaced by 64-bit Bitboards in Level 2.
2. **Sanitizers, Warnings & Code Formatting**:
   - Update `CMakeLists.txt` with strict compiler warnings (`-Wall -Wextra -Wpedantic` on GCC/Clang, `/W4` on MSVC) while suppressing warnings on external dependencies (SFML) via `SYSTEM` include directives.
   - Add CMake option `ENABLE_SANITIZERS` (`-fsanitize=address,undefined` on GCC/Clang).
   - Add `.clang-format` configuration file based on modern LLVM C++ standards.
3. **Unit Testing Integration**:
   - Integrate Catch2 (v3.5.2) via CMake `FetchContent`.
   - Create isolated unit test executable target (`ChessEngineTests`) without linking SFML, covering FEN parsing, move generation edge cases, checkmate, stalemate, and repetition detection.

---

#### Detailed AI Execution Prompt for Level 1

```text
ROLE & OBJECTIVE:
You are a C++ systems programmer. Your task is to integrate Catch2 v3 unit testing, enable strict compiler warnings and sanitizers in CMakeLists.txt without breaking SFML, and fix existing memory leaks in Board (~Board) and fen parsing.

CONSTRAINTS & RULES (CRITICAL):
1. DO NOT refactor the Piece inheritance hierarchy (it will be replaced in Level 2). Keep Piece* pointers as-is, but fix unallocated/un-deleted pointers.
2. DO NOT modify any graphical logic in `src/ui/` or game logic in `src/core/Game.*`.
3. DO NOT leave any `// TODO`, `// Placeholder`, or incomplete code blocks.
4. Keep all existing CLI commands working: `ChessEngine.exe --perft [depth]`, `ChessEngine.exe --fen <fen> <depth>`.

TASK 1: CMakeLists.txt & Build Configuration
- Update `CMakeLists.txt`:
  * Add compiler options:
    - MSVC: `/W4` on ChessEngine target. Suppress warnings on SFML using `SYSTEM` includes.
    - GCC/Clang: `-Wall -Wextra -Wpedantic`.
  * Add CMake options:
    - `option(ENABLE_SANITIZERS "Enable Address and Undefined sanitizers" OFF)`
    - When enabled on GCC/Clang, add `-fsanitize=address,undefined` to compile and link flags.
  * Integrate Catch2 v3 using `FetchContent`:
    ```cmake
    Include(FetchContent)
    FetchContent_Declare(
      Catch2
      GIT_REPOSITORY https://github.com/catchorg/Catch2.git
      GIT_TAG        v3.5.2
    )
    FetchContent_MakeAvailable(Catch2)
    ```
  * Create test executable `ChessEngineTests` compiling test files in `src/tests/unit/*.cpp` and linking `Catch2::Catch2WithMain` along with core engine sources (`src/core/*.cpp`, `src/pieces/*.cpp`).
  * Note: `ChessEngineTests` must NOT link SFML or include `src/ui/*` or `src/main.cpp`.

TASK 2: Memory Leak Cleanup in Board & Fen
- In `src/core/Board.cpp`:
  * Implement destructor `Board::~Board()`:
    - Loop from 0 to 63: if `board[i] != nullptr`, `delete board[i]; board[i] = nullptr;`.
    - If `charBoard != nullptr`, `delete[] charBoard; charBoard = nullptr;`.
  * In `Board::clone()`: Ensure deep copy does not leak existing piece pointers.
- In `src/core/Fen.cpp`:
  * Ensure dynamically allocated buffers in FEN string creation are deleted or converted to `std::string`.

TASK 3: Unit Testing Suite
- Create directory `src/tests/unit/`.
- Add `src/tests/unit/TestFen.cpp`:
  * Test starting FEN round-trip: "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1".
  * Test custom FEN parsing with en-passant and castling rights.
- Add `src/tests/unit/TestMoveGen.cpp`:
  * Test pinned pieces cannot move off pin line.
  * Test castling restrictions when squares are attacked or king in check.
  * Test en-passant capture removes the enemy pawn.
- Add `src/tests/unit/TestBoardState.cpp`:
  * Test checkmate detection (e.g. Scholar's Mate).
  * Test stalemate detection.

VERIFICATION STEPS:
1. Compile the main engine:
   powershell: `cmake -B build -S . ; cmake --build build --config Release`
2. Verify SFML GUI and CLI perft regression:
   `.\build\Release\ChessEngine.exe --perft 3` -> Must output all tests PASSED.
3. Run Catch2 test executable:
   `.\build\Release\ChessEngineTests.exe` -> Must report 100% assertions passing.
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
ROLE & OBJECTIVE:
Refactor the internal board representation in `src/core/Board.*` from `Piece* board[64]` to 64-bit Bitboards (`uint64_t`). Provide high-performance move generation using stack-allocated MoveList while preserving the public API methods required by `src/ui/ChessGraphics.cpp`.

CONVENTIONS & TYPES (MANDATORY):
- Square Indexing: Little-Endian Rank-File (LERF).
  * A1 = 0, B1 = 1, ..., H1 = 7, A2 = 8, ..., H8 = 63.
- File mask A = 0x0101010101010101ULL, Rank 1 = 0x00000000000000FFULL.
- Piece Types: 0: Pawn, 1: Knight, 2: Bishop, 3: Rook, 4: Queen, 5: King.
- Colors: 0: White, 1: Black.

TASK 1: Bitboard Primitives (`src/core/Bitboard.h` & `src/core/Bitboard.cpp`)
- Define:
    ```cpp
    using Bitboard = uint64_t;
    namespace Bitboards {
        inline int popcount(Bitboard b) {
    #if defined(_MSC_VER)
            Return static_cast<int>(__popcnt64(b));
    #else
            Return __builtin_popcountll(b);
    #endif
        }
        Inline Square lsb(Bitboard b) {
    #if defined(_MSC_VER)
            Unsigned long idx;
            _BitScanForward64(&idx, b);
            Return static_cast<Square>(idx);
    #else
            Return static_cast<Square>(__builtin_ctzll(b));
    #endif
        }
        Inline Square popLsb(Bitboard& b) {
            Square sq = lsb(b);
            B &= b - 1;
            Return sq;
        }
    }
    ```

TASK 2: Precomputed Attack Tables (`src/core/Attacks.h` & `src/core/Attacks.cpp`)
- Implement non-sliding attacks (Knight, King, White Pawn, Black Pawn) as arrays:
  * `Bitboard KnightAttacks[64];`
  * `Bitboard KingAttacks[64];`
  * `Bitboard PawnAttacks[2][64];`
- Implement sliding piece attacks for Rook and Bishop using classical precomputed ray attacks or standard Magic Bitboards:
  * Provide `void initAttacks();` called at engine initialization.
  * Provide `Bitboard getRookAttacks(Square sq, Bitboard occ);`
  * Provide `Bitboard getBishopAttacks(Square sq, Bitboard occ);`
  * Queen attacks = `getRookAttacks(sq, occ) | getBishopAttacks(sq, occ);`.

TASK 3: Stack MoveList & State Tracking (`src/core/Board.h`)
- Create `MoveList` struct with no heap allocations:
    ```cpp
    Struct MoveList {
        Move moves[256];
        Size_t count = 0;
        Inline void push(Move m) { moves[count++] = m; }
        Inline const Move* begin() const { return &moves[0]; }
        Inline const Move* end() const { return &moves[count]; }
        Inline Move operator[](size_t i) const { return moves[i]; }
    };
    ```
- Create `StateInfo` struct to store reversible state for `undoMove()`:
    ```cpp
    Struct StateInfo {
        Bitboard castlingRights = 0;
        Square epSquare = -1;
        Int halfmoveClock = 0;
        PieceType capturedPiece = NO_PIECE;
        Uint64_t zobristKey = 0ULL;
    };
    ```
- Replace board state arrays with:
  * `Bitboard pieceBB[6];` (Pawn, Knight, Bishop, Rook, Queen, King)
  * `Bitboard colorBB[2];` (White, Black)
  * Occupancies: `colorBB[0] | colorBB[1]`.

TASK 4: MakeMove / UndoMove & GUI Compatibility Layer
- Implement `makeMove(Move m, StateInfo& state)` and `undoMove(Move m, StateInfo& state)` using bitwise XOR updates.
- GUI Compatibility:
  * `ChessGraphics.cpp` requires `board->getPieceAt(Square sq)` and `board->getCharBoard()`.
  * Maintain compatibility helpers:
    `char getPieceCharAt(Squares sq) const;`
    `PieceType getPieceTypeAt(Squares sq) const;`
    `Colors getPieceColorAt(Squares sq) const;`
  * Update `ChessGraphics.cpp` to query `getPieceCharAt(sq)` or `getPieceTypeAt(sq)` rather than dereferencing legacy `Piece*` pointers.

VERIFICATION COMMANDS (DETERMINISTIC):
1. Build Release:
   `cmake --build build --config Release`
2. Test Perft Position 1 (Initial Position):
   `.\build\Release\ChessEngine.exe --fen "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" 4`
   Expected Node Count: 197281.
3. Test Perft Position 2 (Kiwipete):
   `.\build\Release\ChessEngine.exe --fen "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1" 3`
   Expected Node Count: 97862.
4. Test Perft Position 3:
   `.\build\Release\ChessEngine.exe --fen "8/2p5/3p3r/KP5r/5R1k/8/4P1P1/8 b - - 0 1" 4`
   Expected Node Count: 43238.
If ANY node count differs by even 1, debug move generation (check castling through check, en-passant discovered checks, and pawn promotion flags) before completing.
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
ROLE & OBJECTIVE:
Upgrade `src/core/ChessAI.*` with modern chess search algorithms: Principal Variation Search (PVS), Quiescence Search with stand-pat, 16-byte Transposition Table, Null Move Pruning (NMP), Late Move Reductions (LMR), Killer Moves, and Iterative Deepening.

EXACT ALGORITHMIC RULES & DATA CONTRACTS:

1. Transposition Table Structure & Mate Score Normalization (`src/core/TranspositionTable.h`):
    ```cpp
    Enum TTFlag : uint8_t { NONE = 0, EXACT = 1, LOWERBOUND = 2, UPPERBOUND = 3 };
    #pragma pack(push, 1)
    Struct TTEntry {
        Uint64_t key;       // 8 bytes (Zobrist)
        Int16_t score;      // 2 bytes
        Int16_t eval;       // 2 bytes
        Move move;          // 2 bytes
        Uint8_t depth;      // 1 byte
        Uint8_t flag;       // 1 byte
    };
    #pragma pack(pop)
    Static_assert(sizeof(TTEntry) == 16, "TTEntry must be exactly 16 bytes");
    ```
   * Mate Score Normalization (CRITICAL):
     - When STORING in TT:
       `if (score > MATE_THRESHOLD) score += ply;`
       `else if (score < -MATE_THRESHOLD) score -= ply;`
     - When PROBING from TT:
       `if (storedScore > MATE_THRESHOLD) return storedScore - ply;`
       `else if (storedScore < -MATE_THRESHOLD) return storedScore + ply;`
     - Set `MATE_SCORE = 30000`, `MATE_THRESHOLD = 29000`.

2. Quiescence Search (`quiescenceSearch(int alpha, int beta, int ply)`):
   - Check if in check:
     * If IN CHECK: Do NOT stand-pat. Generate legal evasions, search all of them.
     * If NOT IN CHECK:
       `int standPat = evaluate(board);`
       `if (standPat >= beta) return beta;`
       `if (standPat > alpha) alpha = standPat;`
   - Generate captures only. Order captures using MVV-LVA:
     `score = (victimValue * 10) - attackerValue;`
   - Delta Pruning:
     `if (standPat + QueenValue + 200 < alpha && !isPromotion(move)) skip move;`

3. Principal Variation Search (PVS), NMP, and LMR in `search()`:
   - Null Move Pruning (NMP):
     * Condition: `depth >= 3`, position NOT in check, and side to move has non-pawn material.
     * Make null move (toggle side to move, clear en-passant square).
     * Search with reduced depth: `R = 2 + depth / 4`.
     * Unmake null move. If `nullScore >= beta`, return beta (cutoff).
   - Move Ordering Priority:
     1. TT Move (highest priority).
     2. Good Captures (MVV-LVA score >= 0).
     3. Killer Moves: `killerMoves[ply][0]` and `killerMoves[ply][1]` (quiet moves that caused beta cutoffs).
     4. History Heuristic: `historyTable[color][fromSquare][toSquare]`.
     5. Bad Captures & Remaining Quiet Moves.
   - PVS Loop:
     * For move index 0: Search full window `[alpha, beta]`.
     * For move index > 0:
       - Calculate Late Move Reduction (LMR): if `depth >= 3`, quiet move, not in check, reduce depth by `1 + (moveIndex > 6 ? 1 : 0)`.
       - Search with zero window: `score = -search(-alpha - 1, -alpha, depth - 1 - reduction, ply + 1);`
       - If `score > alpha && score < beta` (re-search needed): search full window `score = -search(-beta, -alpha, depth - 1, ply + 1);`

4. Iterative Deepening Loop (`ChessAI::getBestMove`):
   - Loop `depth = 1` up to target depth or time limit.
   - Maintain Principal Variation array from root.

VERIFICATION TESTS:
1. Tactical Puzzle 1 (Mate in 2):
   `.\build\Release\ChessEngine.exe --fen "r1bqkb1r/pppp1ppp/2n5/4p3/2B1n3/5N2/PPPP1PPP/RNBQK2R w KQkq - 0 5" 4`
   Verify engine avoids blundering and detects best tactical line.
2. Tactical Puzzle 2 (Scholar's Mate detection):
   `.\build\Release\ChessEngine.exe --fen "r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4" 2`
   Engine MUST output `h5xf7#` (best move Qxf7#).
3. Confirm zero illegal moves output in PV and zero infinite loops under `--perft 4`.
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
ROLE & OBJECTIVE:
Implement a classical Tapered Evaluation engine in `src/core/Evaluation.h` and `src/core/Evaluation.cpp`. Taper evaluation smoothly between Middlegame (MG) and Endgame (EG) using PeSTO-style piece-square tables and pawn structure terms.

DATA STRUCTURES & WEIGHTS (MANDATORY):
1. Score Struct:
    ```cpp
    Struct Score {
        Int mg = 0;
        Int eg = 0;
        Inline Score operator+(const Score& o) const { return {mg + o.mg, eg + o.eg}; }
        Inline Score operator-(const Score& o) const { return {mg - o.mg, eg - o.eg}; }
        Inline Score operator*(int factor) const { return {mg * factor, eg * factor}; }
    };
    ```

2. Standard Piece Base Values:
   - Pawn:   `MG = 100`,  `EG = 130`
   - Knight: `MG = 320`,  `EG = 325`
   - Bishop: `MG = 330`,  `EG = 340`
   - Rook:   `MG = 500`,  `EG = 515`
   - Queen:  `MG = 900`,  `EG = 930`
   - King:   `MG = 0`,    `EG = 0`

3. Phase Formula:
   - Phase weights: Knight: 1, Bishop: 1, Rook: 2, Queen: 4.
   - `TotalPhase = 24;`
   - `currentPhase = (knights * 1 + bishops * 1 + rooks * 2 + queens * 4);`
   - Bound phase: `if (currentPhase > 24) currentPhase = 24;`
   - Interpolation:
     ```cpp
     Int interpolate(Score score, int phase) {
         Return (score.mg * phase + score.eg * (24 - phase)) / 24;
     }
     ```

4. Positional Terms:
   - Piece-Square Tables (PSQT): Define `Score PSQT[6][64]` for White (flip square vertically for Black: `sq ^ 56`). Use standard symmetric PeSTO tables for Pawn, Knight, Bishop, Rook, Queen, King.
   - Bishop Pair Bonus: `Score(30, 50)` if a player possesses $\ge 2$ bishops.
   - Doubled Pawns: Penalty `Score(-15, -25)` for each pawn sharing a file with another friendly pawn.
   - Isolated Pawns: Penalty `Score(-20, -20)` for pawns with no friendly pawns on adjacent files.
   - Open File Rook Bonus: Bonus `Score(25, 10)` for rooks on files with no friendly pawns, `Score(15, 10)` for semi-open files.

5. Integration into Search:
   - Implement `int evaluate(const Board& board)`:
     * Sum piece values and PSQTs for White minus Black.
     * Add structural terms (bishop pair, pawn structure, rook files).
     * Calculate phase, interpolate, and return relative to side to move:
       `int eval = interpolate(totalScore, phase);`
       `return (board.sideToMove() == WHITE) ? Eval : -eval;`

VERIFICATION TESTS:
1. Verify Material Symmetry:
   Starting position: `evaluate()` MUST equal exactly 0 (within +/- 5 cp due to tempo/PSQT).
2. Positional Advantage Verification:
   Evaluate FEN with White having a clear passed pawn on the 7th rank:
   `"8/4P3/8/8/8/8/k7/7K w - - 0 1"` -> White score MUST exceed +800 cp.
3. Bishop Pair Test:
   White with bishop pair vs White with bishop + knight -> Bishop pair side MUST have higher evaluation.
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
ROLE & OBJECTIVE:
Implement the Universal Chess Interface (UCI) protocol in `src/core/UCI.h` / `src/core/UCI.cpp` and implement Lazy SMP multithreaded search in `src/core/SearchPool.h` / `src/core/SearchPool.cpp`. Ensure non-blocking `stop` / `quit` handling.

CONSTRAINTS & RULES:
1. All GUI output in UCI mode must conform strictly to UCI specification (lines terminated by `\n`, flushed immediately with `std::endl`).
2. Main thread MUST handle command line parsing and time management; worker threads MUST NOT write directly to `std::cout`.
3. Support Windows & Linux compilation without platform-specific thread calls (use `std::thread`, `std::atomic<bool>`).

TASK 1: Lazy SMP Multithreading (`SearchPool`)
- Create a `SearchPool` class managing $N$ threads:
    ```cpp
    Class SearchPool {
        Std::vector<std::thread> workers;
        Std::atomic<bool> stopFlag{false};
        TranspositionTable* sharedTT;
    Public:
        Void startSearch(Board rootBoard, SearchLimits limits);
        Void stop() { stopFlag.store(true); }
    };
    ```
- Worker behavior:
  * Thread 0 is the primary thread: monitors time, prints UCI info (`info depth ... Score ... Nps ... Pv ...`), and returns `bestmove`.
  * Helper threads (threads 1 to $N-1$): run iterative deepening on identical root board into shared `TranspositionTable`.
  * Apply search diversity: odd-numbered threads search with slight depth reduction or jittered aspiration windows to diversify TT coverage.

TASK 2: UCI Protocol Implementation (`src/core/UCI.cpp`)
- Create main UCI loop listening to `std::cin` line by line:
  * `uci`: Print identification and options:
    `id name ChessEngine`
    `id author Edward Koch`
    `option name Threads type spin default 1 min 1 max 128`
    `option name Hash type spin default 64 min 1 max 1024`
    `uciok`
  * `isready`: Respond with `readyok`.
  * `ucinewgame`: Clear Transposition Table and reset game history.
  * `setoption name Threads value <N>`: Resize SearchPool.
  * `setoption name Hash value <MB>`: Resize Transposition Table.
  * `position [startpos | fen <fen>] [moves <m1> <m2> ...]`:
    - Parse startpos or FEN.
    - Sequentially parse and play the move list (moves formatted in UCI coordinate notation: `e2e4`, `e7e8q`).
  * `go [wtime <ms>] [btime <ms>] [winc <ms>] [binc <ms>] [depth <d>] [movetime <ms>] [infinite]`:
    - Calculate allocated time: `timeAlloc = (wtime / 20) + (winc / 2);`
    - Trigger non-blocking search in `SearchPool`.
  * `stop`: Trigger `searchPool.stop()`, join threads, and output `bestmove <move>`.
  * `quit`: Set stop flag, join all threads, exit process with code 0.

TASK 3: CLI Entry Point Update (`src/main.cpp`)
- If launched with argument `--uci`, immediately invoke `UCI::loop()` and exit.
- Keep all existing CLI flags (`--perft`, `--fen`, `--help`) fully operational for backward compatibility.

VERIFICATION PROTOCOL:
1. Verify via piped standard input test (PowerShell):
   `echo "uci`nisready`nquit" | .\build\Release\ChessEngine.exe --uci`
   Must output `id name`, `option name`, `uciok`, and `readyok` without hanging or crashing.
2. Test Move Generation via UCI:
   `echo "position startpos moves e2e4`ngo depth 4`nquit" | .\build\Release\ChessEngine.exe --uci`
   Must print search progress and output a legal `bestmove`.
3. Scaling Test: Run with `Threads = 1` and `Threads = 4` on a complex tactical position; verify total nodes searched scales and search depth increases faster.
```


