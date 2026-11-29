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

### Level 2: Bitboard Engine Core Refactoring & Sub-Phase Integration Roadmap

#### Diagnostic Post-Mortem: Why Level 2 Stalled & Architectural Remedy
In the initial execution of Level 2, an AI agent successfully generated isolated bitboard primitive files (`src/core/Bitboard.h/.cpp`, `src/core/Attacks.h/.cpp`, and `src/core/MoveList.h`), but failed to tie them into `Board`, `Move`, `PerfTest`, `ChessAI`, or the GUI. 

**Root Causes Identified:**
1. **The Monolithic Refactor Trap**: Replacing polymorphic piece pointers (`Piece* board[64]`) with bitboards across the entire engine in a single step breaks compilation across 15+ files simultaneously. Less capable agents cannot resolve dozens of simultaneous compiler errors across disparate systems.
2. **Coordinate & Indexing Ambiguity**: `plan.md` originally specified Little-Endian Rank-File (LERF, A1=0), whereas the existing codebase (`ChessTypes.h`, `Squares` enum, `Chess::SquareChars`, `fen.piecePlacement`, `ChessGraphics`, and `Attacks.cpp`) uses **Big-Endian Rank-File (BERF: A8 = 0, H8 = 7, A1 = 56, H1 = 63)**. This contradiction causes silent move generator failures and renders boards upside down.
3. **Missing Adapter Bridge**: Agents had no staged migration path. Without an adapter bridging `Board::getAllMoves()` to the new `MoveList` bitboard generator, `PerfTest`, `ChessAI`, and `Game` could not run incrementally.

**The Solution:**
Level 2 is partitioned into **6 concrete, sequential Sub-Phases (2.1 through 2.6)** utilizing the **Adapter/Bridge Pattern**. Each sub-phase has standalone compilation and deterministic verification gates. An agent must complete each sub-phase in order before proceeding to the next.

---

#### Coordinate System & Bitboard Conventions (MANDATORY)

To prevent board inversion and align perfectly with `ChessTypes.h`, `Fen.cpp`, and `ChessGraphics.cpp`:
* **Square Indexing**: Big-Endian Rank-File (BERF):
  ```text
    A8 = 0,  B8 = 1,  C8 = 2,  D8 = 3,  E8 = 4,  F8 = 5,  G8 = 6,  H8 = 7
    A7 = 8,  B7 = 9,  C7 = 10, D7 = 11, E7 = 12, F7 = 13, G7 = 14, H7 = 15
    ...
    A1 = 56, B1 = 57, C1 = 58, D1 = 59, E1 = 60, F1 = 61, G1 = 62, H1 = 63
  ```
* **Bitboard Layout**: Bit `sq` is `(1ULL << sq)`.
  - Square `A8 = 0` -> Bit 0 (`0x0000000000000001ULL`)
  - Square `H8 = 7` -> Bit 7 (`0x0000000000000080ULL`)
  - Square `A1 = 56` -> Bit 56 (`0x0100000000000000ULL`)
  - Square `H1 = 63` -> Bit 63 (`0x8000000000000000ULL`)
* **Standard Masks**:
  - `Rank 8 Mask = 0x00000000000000FFULL`
  - `Rank 7 Mask = 0x000000000000FF00ULL`
  - `Rank 2 Mask = 0x00FF000000000000ULL`
  - `Rank 1 Mask = 0xFF00000000000000ULL`
  - `File A Mask = 0x0101010101010101ULL`
  - `File H Mask = 0x8080808080808080ULL`
* **Piece Types & Colors**:
  - `PAWN = 0, KNIGHT = 1, BISHOP = 2, ROOK = 3, QUEEN = 4, KING = 5`
  - `WHITE = 0, BLACK = 1`
  - Enemy Color: `color ^ 1`

---

#### Detailed Execution Roadmap: Sub-Phases 2.1 to 2.6

```
+---------------------------------------------------------------------------------------+
| Sub-Phase 2.1: Foundation Audit & CMake Wiring                                         |
| - Verify & wire Bitboard.h/.cpp, Attacks.h/.cpp, MoveList.h into CMakeLists.txt        |
+---------------------------------------------------------------------------------------+
                                           |
                                           v
+---------------------------------------------------------------------------------------+
| Sub-Phase 2.2: Board Bitboard State & Square Attack Queries                           |
| - Add pieceBB[6], colorBB[2], StateInfo stack to Board                                 |
| - Implement FEN -> Bitboard initialization                                             |
| - Implement isSquareAttacked(sq, byColor) & isInCheck(color) using Attacks lookup     |
+---------------------------------------------------------------------------------------+
                                           |
                                           v
+---------------------------------------------------------------------------------------+
| Sub-Phase 2.3: Bitboard Legal Move Generation & Adapter Bridge                        |
| - Implement generatePseudoLegalMoves & generateLegalMoves into MoveList                |
| - Pawns, Knights, Sliding rays, Kings, Castling, En Passant                            |
| - Connect Board::getAllMoves(color) adapter bridge to populate mvVector from MoveList  |
+---------------------------------------------------------------------------------------+
                                           |
                                           v
+---------------------------------------------------------------------------------------+
| Sub-Phase 2.4: Bitboard makeMove / undoMove with StateInfo Stack                       |
| - Replace Board::clone() with fast reversible makeMove / undoMove using XOR updates   |
| - Update StateInfo (castling rights, ep square, captured piece, 50-move clock)        |
+---------------------------------------------------------------------------------------+
                                           |
                                           v
+---------------------------------------------------------------------------------------+
| Sub-Phase 2.5: Decouple Move, Game, ChessGraphics & Retire Piece Polymorphism          |
| - Update Move struct to carry piece types rather than raw Piece*                      |
| - Update Game.cpp and ChessGraphics.cpp to query Board character/type APIs             |
| - Remove/retire src/pieces/* from CMakeLists.txt build target                          |
+---------------------------------------------------------------------------------------+
                                           |
                                           v
+---------------------------------------------------------------------------------------+
| Sub-Phase 2.6: Verification & Gold-Standard Performance Benchmark                      |
| - Verify Catch2 unit tests pass 100%                                                  |
| - Run Perft 4 Gold Standard benchmark; verify 100% PASSED and log NPS gain (>1M NPS)  |
+---------------------------------------------------------------------------------------+
```

---

#### Detailed AI Execution Prompts for Level 2 Sub-Phases

##### Sub-Phase 2.1: Foundation Audit & Build System Integration
```text
OBJECTIVE:
Ensure `src/core/Bitboard.h`, `src/core/Bitboard.cpp`, `src/core/Attacks.h`, `src/core/Attacks.cpp`, and `src/core/MoveList.h` are compiled cleanly in CMakeLists.txt and verify coordinate consistency.

ACTIONS:
1. Verify `CMakeLists.txt` automatically includes these files via `file(GLOB_RECURSE CORE_SOURCES ...)`. If hardcoded or missing, add them.
2. In `src/core/Attacks.cpp`: Ensure precomputed attacks match the BERF coordinate convention (A8 = 0, H1 = 63):
   - White pawn attacks from `sq` land on `(sq - 9)` (if file > 0) and `(sq - 7)` (if file < 7).
   - Black pawn attacks from `sq` land on `(sq + 7)` (if file > 0) and `(sq + 9)` (if file < 7).
   - Rook/Bishop rays step through rank/file bounds correctly.
3. In `src/core/MoveList.h`: Ensure `StateInfo` struct contains:
   ```cpp
   struct StateInfo {
       uint8_t castlingRights;      // Bits: 1=WK, 2=WQ, 4=BK, 8=BQ
       Squares epSquare;            // INVALID if none
       int fiftyMoveRule;           // Halfmove clock
       PieceTypes capturedPiece;    // NUM_PIECES if none
       uint64_t zobristKey;
   };
   ```
4. Verify compilation: `cmake --build build --config Release`.
```

##### Sub-Phase 2.2: Board Bitboard State & Square Attack Queries
```text
OBJECTIVE:
Integrate 64-bit Bitboards into `Board` class and implement square attack/check detection routines.

ACTIONS IN `src/core/Board.h`:
1. Add bitboard state members:
   ```cpp
   Bitboard pieceBB[NUM_PIECES]; // PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING
   Bitboard colorBB[2];          // WHITE, BLACK
   std::vector<StateInfo> stateHistory;
   StateInfo currentState;
   ```
2. Add inline bitboard query helpers:
   ```cpp
   inline Bitboard getOccupied() const { return colorBB[WHITE] | colorBB[BLACK]; }
   inline Bitboard getOccupied(Colors c) const { return colorBB[c]; }
   PieceTypes getPieceTypeAt(Squares sq) const;
   Colors getPieceColorAt(Squares sq) const;
   char getPieceCharAt(Squares sq) const;
   bool isSquareEmpty(Squares sq) const;
   ```
3. Add attack query declarations:
   ```cpp
   bool isSquareAttacked(Squares sq, Colors byColor) const;
   bool isInCheck(Colors color) const;
   Squares getKingSquare(Colors color) const;
   ```

ACTIONS IN `src/core/Board.cpp`:
1. In `Board::initializeBoard()`:
   - Call `Attacks::initAttacks();` once.
   - Clear `pieceBB` and `colorBB` to 0.
   - Populate bitboards directly from `fen.piecePlacement`:
     For board index `sq` (0 to 63): set `pieceBB[type] |= (1ULL << sq)` and `colorBB[color] |= (1ULL << sq)`.
   - Initialize `currentState.castlingRights` from `fen.castling`:
     WK = (1 << 0), WQ = (1 << 1), BK = (1 << 2), BQ = (1 << 3).
   - Initialize `currentState.epSquare` from `fen.enPassant`.
   - Initialize `currentState.fiftyMoveRule` and `currentState.capturedPiece = NUM_PIECES`.
2. Implement `isSquareAttacked(Squares sq, Colors byColor)`:
   - Enemy pawns: `(Attacks::getPawnAttacks(byColor == WHITE ? BLACK : WHITE, sq) & pieceBB[PAWN] & colorBB[byColor]) != 0`
   - Enemy knights: `(Attacks::getKnightAttacks(sq) & pieceBB[KNIGHT] & colorBB[byColor]) != 0`
   - Enemy king: `(Attacks::getKingAttacks(sq) & pieceBB[KING] & colorBB[byColor]) != 0`
   - Enemy bishops/queens: `(Attacks::getBishopAttacks(sq, getOccupied()) & (pieceBB[BISHOP] | pieceBB[QUEEN]) & colorBB[byColor]) != 0`
   - Enemy rooks/queens: `(Attacks::getRookAttacks(sq, getOccupied()) & (pieceBB[ROOK] | pieceBB[QUEEN]) & colorBB[byColor]) != 0`
3. Implement `isInCheck(Colors color)`:
   - Find king square: `Squares kingSq = getKingSquare(color);`
   - Return `isSquareAttacked(kingSq, color == WHITE ? BLACK : WHITE);`

VERIFICATION:
Compile engine and run Catch2 unit tests (`TestFen`, `TestBoardState`) to ensure FEN loading into bitboards is sound.
```

##### Sub-Phase 2.3: Bitboard Move Generation & Adapter Bridge
```text
OBJECTIVE:
Implement full move generation (Pawns, Knights, Sliding pieces, Kings, Castling, En Passant) using bitboards into `MoveList`, and wire `Board::getAllMoves(Colors)` to it as an adapter bridge.

ACTIONS IN `src/core/Board.cpp`:
1. Implement `generatePseudoLegalMoves(MoveList& moveList, Colors color) const`:
   - Occupancy masks: `Bitboard occupied = getOccupied(); Bitboard friendly = colorBB[color]; Bitboard enemy = colorBB[color ^ 1];`
   - **Pawns**: Single/double pushes, captures, EP, promotions (Q, R, B, N).
   - **Knights**: `Attacks::getKnightAttacks(sq) & ~friendly`.
   - **Sliding**: `Attacks::getBishopAttacks`, `getRookAttacks`, `getQueenAttacks`.
   - **King & Castling**: Kingside/Queenside checks.
2. Implement `generateLegalMoves(MoveList& moveList, Colors color)`:
   - Filter pseudo-legal moves by testing if `isInCheck(color)` after move.
3. Wire the Adapter Bridge:
   ```cpp
   mvVector* Board::getAllMoves(Colors pieceColor) {
       mvVector& moves = (pieceColor == WHITE) ? whiteMoves : blackMoves;
       moves.clear();
       MoveList legalList;
       generateLegalMoves(legalList, pieceColor);
       moves.reserve(legalList.size());
       for (int i = 0; i < legalList.size(); ++i) {
           moves.push_back(legalList[i]);
       }
       return &moves;
   }
   ```
   *CRITICAL BENEFIT*: Returns `mvVector*`, so `PerfTest::runPerft`, `ChessAI`, `Game`, and tests immediately execute the bitboard generator without modifying search code!
```

##### Sub-Phase 2.4: Bitboard makeMove / undoMove with StateInfo Stack
```text
OBJECTIVE:
Implement fast bitboard `makeMove(Move move)` and `undoMove()` using XOR updates, storing reversible history in `stateHistory`, and retiring `Board::clone()`.

ACTIONS IN `src/core/Board.cpp`:
1. In `Board::makeMove(Move move)`:
   - Push `currentState` into `stateHistory`.
   - Identify moving piece type `pt = getPieceTypeAt(move.start)`.
   - Identify captured piece type `captured = getPieceTypeAt(move.end)`.
   - Record `currentState.capturedPiece = captured`.
   - Clear `currentState.epSquare = INVALID`.
   - Update bitboards with bitwise XOR:
     * `pieceBB[pt] ^= (1ULL << move.start) | (1ULL << move.end);`
     * `colorBB[turn] ^= (1ULL << move.start) | (1ULL << move.end);`
   - If capture:
     * `pieceBB[captured] ^= (1ULL << move.end);`
     * `colorBB[turn ^ 1] ^= (1ULL << move.end);`
   - Special Cases:
     * **En Passant**: If `pt == PAWN` and `move.end == oldEpSquare`: remove enemy pawn at `(turn == WHITE ? move.end + 8 : move.end - 8)`.
     * **Pawn Double Push**: If `pt == PAWN && abs(move.start - move.end) == 16`: set `currentState.epSquare = (move.start + move.end) / 2`.
     * **Promotion**: Remove pawn from `move.end`, add `move.targetPromotion` to `move.end`.
     * **Castling**: If `pt == KING && abs(move.start - move.end) == 2`: XOR move the corresponding rook from corner to castled square.
   - Update Castling Rights:
     * If king moves: clear both castling bits for that color.
     * If rook moves from or to corner square (A1, H1, A8, H8): clear specific castling bit.
   - Update Fifty-Move Rule:
     * Reset to 0 if pawn move or capture; else increment.
   - Toggle active turn: `fen.activeColor = (fen.activeColor == WHITE ? BLACK : WHITE)`.
   - Update `setCharBoard();` to keep character array in sync.

2. In `Board::undoMove()`:
   - Pop and restore `currentState = stateHistory.back(); stateHistory.pop_back();`
   - Reverse the XOR updates performed in `makeMove`.
   - Toggle active turn back.
   - Update `setCharBoard();`.

3. In `src/core/Board.h`:
   - Deprecate `Board* clone();` or re-implement as a lightweight copy constructor copying bitboards and `currentState`.
```

##### Sub-Phase 2.5: Decouple Move, Game, ChessGraphics & Retire Piece Polymorphism
```text
OBJECTIVE:
Remove raw `Piece*` dependencies from `Move`, `Game`, and `ChessGraphics`, deprecating the polymorphic `src/pieces/*` classes.

ACTIONS:
1. In `src/core/Move.h` and `Move.cpp`:
   - Replace `Piece* pieceMoved`, `Piece* pieceCaptured`, `Piece* piecePromoted` with:
     `PieceTypes pieceMoved;`
     `PieceTypes pieceCaptured;`
     `PieceTypes piecePromoted;`
     `Colors colorMoved;`
2. In `src/ui/ChessGraphics.cpp`:
   - `preparePieces()` and `drawPieces()` already read `const char* board` from `board->getCharBoard()`. Keep this untouched!
   - In `drawHighlights(Board* board, Squares selectedSquare)`: query legal moves from `board->getAllMoves()` where `start == selectedSquare` and draw highlight rects on `move.end`.
3. In `src/core/Game.cpp`:
   - Replace `Piece* currentPiece` with `Squares selectedSquare = INVALID;`.
   - On square click: if own piece on `sq`, set `selectedSquare = sq`. If legal move target, execute `board->makeMove(m)`.
4. In `CMakeLists.txt`:
   - Remove `src/pieces/*.cpp` from compilation targets once `Board` no longer includes piece headers (`#include "pieces/Pawn.h"` etc.).

VERIFICATION:
Verify GUI launches and Human vs Human game can be played cleanly:
`.\build\Release\ChessEngine.exe`
```

##### Sub-Phase 2.6: Gold Standard Verification & Benchmark Gate
```text
OBJECTIVE:
Execute full verification suite to guarantee zero move generation regressions and measure NPS speedup.

VERIFICATION PROTOCOL (DETERMINISTIC):
1. Build Target in Release:
   `cmake --build build --config Release`
2. Run Unit Test Target:
   `.\build\Release\ChessEngineTests.exe`
   -> Must report 100% assertions passing.
3. Intermediate Perft Depth 3 Check:
   `.\build\Release\ChessEngine.exe --perft 3`
   -> All positions MUST output PASSED!
4. The Gold Standard Perft Depth 4 Benchmark:
   `.\build\Release\ChessEngine.exe --perft 4`
   -> Position 1 (Initial): 197,281 nodes - MUST PASS
   -> Position 2 (Kiwipete): 4,085,603 nodes - MUST PASS
   -> Position 3: 43,238 nodes - MUST PASS
   -> Position 4: 422,333 nodes - MUST PASS
   -> Position 5: 2,103,487 nodes - MUST PASS
   -> Position 6: 3,894,594 nodes - MUST PASS
5. Performance Benchmark Comparison:
   - Compute total time and average NPS.
   - Compare with polymorphic baseline (~71,875 NPS). Target: > 1,000,000 NPS.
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


