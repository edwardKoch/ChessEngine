# ChessEngine Architectural Upgrade Plan & AI Execution Roadmap

## Completed Summary

The following foundational architecture and Level 1–2 milestones are **verified complete** in the codebase (`build/Release/ChessEngine.exe` and `build/Release/ChessEngineTests.exe` compile with 0 warnings under `/W4`, all 32 Catch2 assertions pass, and Perft depth 1–3 passes at ~2.17M NPS):

* **Build, Tooling & Quality Gates:** `CMakeLists.txt` (C++17, `/W4` / `-Wall -Wextra -Wpedantic`, `ENABLE_SANITIZERS`, SFML 2.6.1, Catch2 v3.5.2), `.clang-format`, and `build.ps1` (with `$LASTEXITCODE` checks and `-CleanApp`) are in place.
* **Bitboard Core & Attack Tables:** `src/core/Bitboard.h/.cpp`, `src/core/Attacks.h/.cpp` (with `Attacks::initAttacks()` idempotency guard), and `src/core/MoveList.h` (`MoveList`, `StateInfo`) are implemented using Big-Endian Rank-File (`A8=0..H1=63`).
* **Bitboard Board State & Move Generation:** `Board` (`src/core/Board.h/.cpp`) maintains `pieceBB[NUM_PIECES]`, `colorBB[2]`, `stateHistory`, and `currentState`, and implements `generatePseudoLegalMoves`, `generateLegalMoves`, `makeMove`, `undoMove`, `isSquareAttacked`, `isInCheck`, `getKingSquare`, `getPieceTypeAt`, `getPieceColorAt`, `getPieceCharAt`, and `isSquareEmpty`.
* **UI & Legacy `Piece*` Decoupling:** `Move` (`src/core/Move.h/.cpp`), `Game` (`src/core/Game.cpp`), `ChessGraphics` (`src/ui/ChessGraphics.cpp`), `Board.h`, and `PerfTest.cpp` are decoupled from `Piece*`; `src/pieces` is removed from `CMakeLists.txt` sources and include directories.
* **Unit & Perft Test Suites:** `TestFen.cpp`, `TestBoardState.cpp`, `TestMoveGen.cpp`, and `TestBitboards.cpp` (`src/tests/unit/`) pass; `PerfTest` (`src/tests/PerfTest.cpp`) passes all 6 standard positions.

---

## Audit Findings & Guardrails

### Residual Debt & Incomplete Items Flagged During Audit
1. **Remaining Legacy `ChessAI` & `Board` Cleanup (Scheduled in Tasks 3, 4, and 8):**
   - `src/core/Board.h:293` still has an unused `uint64_t zobristKey;` member alongside `currentState.zobristKey` (to be removed in Task 3).
   - `src/core/ChessAI.h:24`, `src/core/ChessAI.cpp:18,522` still reference `class Piece;`, `#include "pieces/Piece.h"`, and stub `getPsqtModifier(Board*, Piece*)` (to be removed in Task 4).
   - `src/core/ChessAI.cpp:580` has `// TODO - Check for friendly pieces in the move list` inside `calculateProtectionScore` (to be removed in Task 8).
2. **Levels 3, 4, and 5 (Not Started):**
   - `TranspositionTable.h/.cpp` still uses legacy `TranspositionEntry` and `key % tableSize`.
   - `Zobrist.h` lacks `#pragma once` and uses `static` arrays instead of C++17 `inline` variables.
   - `ChessAI` still uses two-sided `miniMax` + `std::async` + `board->clone()` and legacy static evaluation.
   - `Evaluation.h/.cpp`, `SearchPool.h/.cpp`, `UCI.h/.cpp`, `TestTT.cpp`, `TestZobrist.cpp`, `TestSearch.cpp`, `TestEval.cpp`, and `.github/workflows/ci.yml` do not exist yet.

### Mandatory Repository Guardrails (All Junior Agents Must Obey)
* **Square Indexing (BERF):** `A8 = 0, B8 = 1, ..., H8 = 7`, `A1 = 56, ..., H1 = 63`, `INVALID = 64` (`src/core/ChessTypes.h`).
* **Bitboard Layout:** Bit `sq` is `(1ULL << sq)`. `Rank 8 = 0x00000000000000FFULL`, `Rank 1 = 0xFF00000000000000ULL`, `File A = 0x0101010101010101ULL`, `File H = 0x8080808080808080ULL`.
* **Enums (`src/core/ChessTypes.h`):** `Colors`: `WHITE = 0, BLACK = 1`; `PieceTypes`: `PAWN = 0, KNIGHT = 1, BISHOP = 2, ROOK = 3, QUEEN = 4, KING = 5, NUM_PIECES = 6`.
* **Do NOT Reintroduce `src/pieces/*`:** Never add `src/pieces/*.cpp` to `CMakeLists.txt` or `#include "pieces/..."` in any file.
* **Zero Warnings & Zero Stubs:** All builds must compile with 0 warnings under `/W4`. Never leave `// TODO` comments or stub functions.
* **Windows Build & Test Commands:**
  ```powershell
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 3
  ```

---

## Remaining Atomic Tasks (Ordered by Dependency)

### Task 2 (Sub-Phase 3.1): 16-Byte Transposition Table Contract
- [ ] Replace `TranspositionEntry` with 16-byte `TTEntry`, `TTFlag`, bitmask indexing, packed moves, mate normalization, and `TestTT.cpp`.

```text
Objective: Refactor TranspositionTable into a 16-byte cache-aligned TTEntry table with power-of-2 bitmask indexing, packed moves, mate-score normalization, and unit tests.

Allowed Files (Strict Scope):
- Read: src/core/Move.h, src/core/ChessTypes.h
- Read/Edit: src/core/TranspositionTable.h, src/core/TranspositionTable.cpp
- Create: src/tests/unit/TestTT.cpp
- FORBIDDEN: Do NOT edit Board.*, ChessAI.*, Game.*, CMakeLists.txt, or UI files.

Existing Context / Interfaces to Use:
- `src/core/ChessTypes.h` already defines `enum TranspositionFlag { EXACT, LOWERBOUND, UPPERBOUND };`. Use a distinct `enum TTFlag : uint8_t` in `TranspositionTable.h` to avoid name collisions.
- `Move` (`src/core/Move.h`) has public fields `Squares start`, `Squares end`, and `char targetPromotion` (`'\0'` if none, or `'Q','R','B','N','q','r','b','n'`).
- `CMakeLists.txt` automatically globs `src/tests/unit/*.cpp`.

Step-by-Step Implementation Rules:
1. In `src/core/TranspositionTable.h`:
   - Define `constexpr int MATE_SCORE = 30000;` and `constexpr int MATE_THRESHOLD = 29000;`.
   - Define `enum TTFlag : uint8_t { TT_NONE = 0, TT_EXACT = 1, TT_LOWERBOUND = 2, TT_UPPERBOUND = 3 };`.
   - Define `struct alignas(16) TTEntry { uint64_t key = 0; int16_t score = 0; int16_t eval = 0; uint16_t move = 0; uint8_t depth = 0; uint8_t flag = TT_NONE; };` and `static_assert(sizeof(TTEntry) == 16, "TTEntry must be exactly 16 bytes");`.
   - Implement `inline uint16_t packMove(const Move& m)` encoding bits 0..5 = `start`, bits 6..11 = `end`, bits 12..14 = promo code (`0=none, 1=KNIGHT, 2=BISHOP, 3=ROOK, 4=QUEEN`).
   - Implement `inline void unpackMove(uint16_t packed, Squares& start, Squares& end, char& promoChar, Colors sideToMove)` returning uppercase `'N','B','R','Q'` for `WHITE`, lowercase for `BLACK`, and `'\0'` for `0`.
   - Update `TranspositionTable` public API:
     - `explicit TranspositionTable(size_t numEntries = (1 << 20));`
     - `void resize(size_t numEntries);`
     - `void clear();`
     - `void store(uint64_t key, int depth, int score, int eval, TTFlag flag, uint16_t move, int ply);`
     - `bool probe(uint64_t key, int depth, int alpha, int beta, int& outScore, uint16_t& outMove, int ply) const;`
2. In `src/core/TranspositionTable.cpp`:
   - Enforce power-of-2 `tableSize` (round down to nearest power of 2, minimum 1) and index exclusively via `key & (tableSize - 1)` (never `%`).
   - In `store`: normalize mate scores before storing (`if (score > MATE_THRESHOLD) score += ply; else if (score < -MATE_THRESHOLD) score -= ply;`) and cast explicitly to `int16_t` / `uint8_t` with zero `/W4` narrowing warnings.
   - In `probe`: if `entry.key != key`, return `false`. On key match, ALWAYS set `outMove = entry.move;`. Only return `true` if `entry.depth >= depth` AND (`entry.flag == TT_EXACT`, or `entry.flag == TT_LOWERBOUND && normScore >= beta`, or `entry.flag == TT_UPPERBOUND && normScore <= alpha`), after denormalizing mate scores (`if (s > MATE_THRESHOLD) s -= ply; else if (s < -MATE_THRESHOLD) s += ply;`).
3. Create `src/tests/unit/TestTT.cpp` (`#include <catch2/catch_test_macros.hpp>`) testing:
   - `sizeof(TTEntry) == 16`.
   - `packMove`/`unpackMove` round-trip for normal moves and promotions (both colors).
   - `store`/`probe` for `TT_EXACT`, `TT_LOWERBOUND`, `TT_UPPERBOUND`, and shallow-depth miss still setting `outMove`.
   - Mate normalization: storing `MATE_SCORE - 5` at `ply = 5` and probing at `ply = 3` returns `MATE_SCORE - 3`.
4. Do NOT leave `TranspositionEntry` references, `// TODO` comments, or compiler warnings.

Verification & Done Criteria:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
Build must succeed with 0 warnings and all Catch2 tests (including `TestTT`) must PASS.
```

---

### Task 3 (Sub-Phase 3.2): Incremental Zobrist Hashing in `Board`
- [ ] Upgrade `Zobrist.h` to C++17 `inline` keys with SplitMix64 `init()`, wire incremental XOR updates into `Board::makeMove`, and add `TestZobrist.cpp`.

```text
Objective: Add C++17 inline Zobrist keys with deterministic initialization and wire incremental Zobrist hashing into Board with unit tests.

Allowed Files (Strict Scope):
- Read: src/core/MoveList.h, src/core/ChessTypes.h
- Read/Edit: src/core/Zobrist.h, src/core/Board.h, src/core/Board.cpp
- Create: src/tests/unit/TestZobrist.cpp
- FORBIDDEN: Do NOT edit ChessAI.*, Game.*, CMakeLists.txt, or UI files.

Existing Context / Interfaces to Use:
- `src/core/Zobrist.h` currently has no `#pragma once` and declares `static` arrays `pieceKeys[2][6][64]`, `sideToMoveKey`, `castlingKeys[16]`, `enPassantKeys[8]`, `initialized` inside `namespace Zobrist`.
- `Board` (`src/core/Board.h:293`) has an unused `uint64_t zobristKey;` member alongside `StateInfo currentState;` (`currentState.zobristKey`).
- `Board::makeMove(Move move)` (`src/core/Board.cpp:1028-1106`) already computes `us`, `them`, `pt`, `captured`, `oldEp`, and updates `pieceBB`, `colorBB`, `currentState.epSquare`, and `currentState.castlingRights`.

Step-by-Step Implementation Rules:
1. In `src/core/Zobrist.h`:
   - Add `#pragma once` at the top.
   - Convert `static` variables in `namespace Zobrist` to C++17 `inline` variables (`pieceKeys[2][6][64]{}`, `sideToMoveKey = 0ULL`, `castlingKeys[16]{}`, `enPassantKeys[8]{}`, `initialized = false`).
   - Add `inline void init()` guarded by `if (initialized) return; initialized = true;` populating all keys via a deterministic SplitMix64 PRNG with a fixed seed (e.g., `0x123456789ABCDEF0ULL`).
2. In `src/core/Board.h`:
   - Remove the unused `uint64_t zobristKey;` member (line 293).
   - Declare public methods:
     - `uint64_t computeZobristKey() const;`
     - `inline uint64_t getZobristKey() const { return currentState.zobristKey; }`
3. In `src/core/Board.cpp`:
   - `#include "core/Zobrist.h"` and call `Zobrist::init();` inside `Board::initializeBoard()`.
   - Implement `Board::computeZobristKey() const`: XOR `Zobrist::pieceKeys[color][pt][sq]` for all occupied squares `0..63`, XOR `Zobrist::sideToMoveKey` if `fen.activeColor == BLACK`, XOR `Zobrist::castlingKeys[currentState.castlingRights & 0xF]`, and XOR `Zobrist::enPassantKeys[currentState.epSquare % 8]` if `currentState.epSquare != INVALID`.
   - At the end of `Board::initializeBoard()`, set `currentState.zobristKey = computeZobristKey();`.
   - In `Board::makeMove(Move move)`, incrementally update `currentState.zobristKey` via XORs (do NOT call `computeZobristKey()` inside `makeMove()`):
     - Save `uint8_t oldCastling = currentState.castlingRights;` before updating castling rights.
     - If `oldEp != INVALID`, XOR `Zobrist::enPassantKeys[oldEp % 8]`.
     - If `move.targetPromotion != '\0'`, XOR `pieceKeys[us][PAWN][move.start]` and `pieceKeys[us][promoType][move.end]`; else XOR `pieceKeys[us][pt][move.start]` and `pieceKeys[us][pt][move.end]`.
     - If `captured != NUM_PIECES`, XOR `pieceKeys[them][captured][move.end]`.
     - If en passant (`pt == PAWN && move.end == oldEp`), XOR `pieceKeys[them][PAWN][epCapSq]`.
     - If castling (`pt == KING && std::abs((int)move.start - (int)move.end) == 2`), XOR `pieceKeys[us][ROOK][rookStart]` and `pieceKeys[us][ROOK][rookEnd]`.
     - After updating `currentState.epSquare` and `currentState.castlingRights`, XOR `enPassantKeys[currentState.epSquare % 8]` (if `!= INVALID`), `castlingKeys[oldCastling]`, `castlingKeys[currentState.castlingRights]`, and `sideToMoveKey`.
   - In `Board::undoMove()`, `currentState = prevState;` restores `zobristKey` automatically.
4. Create `src/tests/unit/TestZobrist.cpp` (`#include <catch2/catch_test_macros.hpp>`) verifying:
   - `makeMove` + `undoMove` restores exact `getZobristKey()`, and `getZobristKey() == computeZobristKey()` holds after normal moves, captures, castling, en passant, and promotions.
   - Transposition test: `1. Nf3 Nf6 2. Nc3 Nc6` and `1. Nc3 Nc6 2. Nf3 Nf6` produce identical `getZobristKey()`.
5. Do NOT leave `// TODO` comments or compiler warnings.

Verification & Done Criteria:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 3
Build must succeed with 0 warnings, all Catch2 tests (including `TestZobrist`) must PASS, and all 6 perft depth 3 positions must PASS.
```

---

### Task 4 (Sub-Phase 3.3): Quiescence Search, Negamax Core & MVV-LVA in `ChessAI`
- [ ] Replace `ChessAI::miniMax`/`board->clone()` with single-board Negamax, Quiescence Search, MVV-LVA capture ordering, and `TestSearch.cpp`.

```text
Objective: Replace ChessAI's cloned-board minimax with single-board makeMove/undoMove Negamax, Quiescence Search with MVV-LVA + delta pruning, and unit tests.

Allowed Files (Strict Scope):
- Read: src/core/EvaluationTypes.h, src/core/MoveList.h, src/core/TranspositionTable.h
- Read/Edit: src/core/Board.h, src/core/ChessAI.h, src/core/ChessAI.cpp
- Create: src/tests/unit/TestSearch.cpp
- FORBIDDEN: Do NOT edit Board.cpp, Game.*, UI files, or CMakeLists.txt.

Existing Context / Interfaces to Use:
- `Board::makeMove()` does NOT update `gameStatus` (for perft speed), so terminal states during search MUST be detected via `MoveList moves; board->generateLegalMoves(moves, us);` (`moves.empty()` -> `inCheck ? (-MATE_SCORE + ply) : 0`).
- `MATE_SCORE` (`30000`) is defined in `src/core/TranspositionTable.h`.
- `ChessAI::evaluateBoard(Board* board)` currently returns a score from WHITE's perspective (`+` = White ahead).
- `Game.cpp` calls `ChessAI::getBestMove(Board* boardIn, Colors color)` and `ChessAI::setDepth(int)`.

Step-by-Step Implementation Rules:
1. In `src/core/Board.h`, add two public const inline getters:
   - `inline Colors getSideToMove() const { return fen.activeColor; }`
   - `inline Bitboard getPieceBB(PieceTypes pt) const { return pieceBB[pt]; }`
2. In `src/core/ChessAI.h` and `src/core/ChessAI.cpp`:
   - Remove unused `class Piece;`, `#include "pieces/Piece.h"`, and `getPsqtModifier(Board*, Piece*)`.
   - Add `int evaluateSideToMove(Board* board)` returning `(board->getSideToMove() == WHITE) ? evaluateBoard(board) : -evaluateBoard(board);`.
   - Implement `int quiescenceSearch(Board* board, int alpha, int beta, int ply)`:
     - Increment `nodesSearched`. If `ply >= 64`, return `evaluateSideToMove(board);`.
     - Check `bool inCheck = board->isInCheck(board->getSideToMove());`.
     - Generate legal moves into `MoveList moves; board->generateLegalMoves(moves, board->getSideToMove());`.
     - If `moves.empty()`, return `inCheck ? (-MATE_SCORE + ply) : 0;`.
     - If `!inCheck`: compute `int standPat = evaluateSideToMove(board);`; if `standPat >= beta`, return `beta;`; if `standPat > alpha`, `alpha = standPat;`.
     - If `inCheck`, search all legal evasions; otherwise filter to captures/promotions (`!board->isSquareEmpty(m.end) || m.isEnPassant || m.targetPromotion != '\0'`).
     - Score captures with MVV-LVA (`victimScore * 10 - attackerScore`; use `PAWN_SCORE` when `m.isEnPassant == true` because `board->getPieceTypeAt(m.end)` is `NUM_PIECES`) and sort descending.
     - Apply Delta Pruning when `!inCheck`: skip capture if `standPat + QUEEN_SCORE + 200 < alpha && m.targetPromotion == '\0'`.
     - Recurse with `board->makeMove(m); int score = -quiescenceSearch(board, -beta, -alpha, ply + 1); board->undoMove();`. Update `alpha` and return `beta` on `score >= beta`.
   - Convert `ChessAI` search to single-board `makeMove`/`undoMove` Negamax (removing `board->clone()` and `evaluateRootMove`), calling `quiescenceSearch(board, alpha, beta, ply)` at `depth <= 0`, while keeping `getBestMove(Board*, Colors)` and `setDepth(int)` working without mutating `boardIn` on return.
   - Use `-31000` / `+31000` for initial alpha/beta bounds (NEVER `INT_MIN`, as negating `INT_MIN` is UB).
3. Create `src/tests/unit/TestSearch.cpp` (`#include <catch2/catch_test_macros.hpp>`) verifying:
   - Mate-in-1 (`"r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4"`, expects `H5 -> F7`).
   - Capture undefended queen (`"4k3/8/8/3q4/8/8/3R4/4K3 w - - 0 1"`, expects `D2 -> D5`).
4. Do NOT leave `// TODO` stubs or compiler warnings.

Verification & Done Criteria:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 3
Build must succeed with 0 warnings, all Catch2 tests (including `TestSearch`) must PASS, and all 6 perft depth 3 positions must PASS.
```

---

### Task 5 (Sub-Phase 3.4): Iterative Deepening, PVS, NMP, LMR & Move Ordering
- [ ] Add `makeNullMove`/`undoNullMove` to `Board`, implement `negamaxPVS` with TT, Killers, History, NMP, LMR, and Iterative Deepening in `ChessAI`.

```text
Objective: Upgrade ChessAI to Iterative Deepening with PVS, Transposition Table probing/storing, Null Move Pruning, Late Move Reductions, Killer/History move ordering, and a mate-in-2 test.

Allowed Files (Strict Scope):
- Read: src/core/TranspositionTable.h, src/core/Zobrist.h, src/core/MoveList.h
- Read/Edit: src/core/Board.h, src/core/Board.cpp, src/core/ChessAI.h, src/core/ChessAI.cpp, src/tests/unit/TestSearch.cpp
- FORBIDDEN: Do NOT edit Game.*, UI files, CMakeLists.txt, or Board::makeMove/undoMove/generateLegalMoves.

Existing Context / Interfaces to Use:
- `Board` has `stateHistory`, `currentState`, `fen.activeColor`, `getZobristKey()`, `getOccupied(Colors)`, `getPieceBB(PieceTypes)`.
- `TranspositionTable` (`src/core/TranspositionTable.h`) provides `probe(...)`, `store(...)`, `packMove(...)`, `MATE_SCORE`, `TT_EXACT`, `TT_LOWERBOUND`, `TT_UPPERBOUND`.

Step-by-Step Implementation Rules:
1. In `src/core/Board.h` and `src/core/Board.cpp`, implement:
   - `void makeNullMove()`: push `currentState` to `stateHistory`, save `oldEp = currentState.epSquare`, set `currentState.epSquare = INVALID`, if `oldEp != INVALID` XOR `Zobrist::enPassantKeys[oldEp % 8]`, toggle `fen.activeColor`, XOR `Zobrist::sideToMoveKey`.
   - `void undoNullMove()`: pop `prevState` from `stateHistory`, set `currentState = prevState`, toggle `fen.activeColor`.
2. In `src/core/ChessAI.h` and `src/core/ChessAI.cpp`:
   - Add members: `TranspositionTable tt;`, `uint16_t killerMoves[64][2]{};`, `int historyTable[2][64][64]{};`.
   - Implement `int negamaxPVS(Board* board, int depth, int alpha, int beta, int ply, bool allowNull)`:
     - If `depth <= 0`, return `quiescenceSearch(board, alpha, beta, ply);`.
     - Increment `nodesSearched`. Save `int origAlpha = alpha;`.
     - Probe `tt.probe(board->getZobristKey(), depth, alpha, beta, ttScore, ttMove, ply)`: if true and `ply > 0`, return `ttScore`.
     - Generate legal moves via `MoveList moves; board->generateLegalMoves(moves, us);`. If `moves.empty()`, return `inCheck ? (-MATE_SCORE + ply) : 0;`.
     - Null Move Pruning: if `allowNull && ply > 0 && depth >= 3 && !inCheck` and `(board->getOccupied(us) & ~(board->getPieceBB(PAWN) | board->getPieceBB(KING))) != 0ULL`, call `makeNullMove()`, search at `depth - 1 - (2 + depth / 4)` with `[-beta, -beta + 1]`, call `undoNullMove()`, and return `beta` if `nullScore >= beta`.
     - Score and sort moves: TT move (`1,000,000`), Captures via MVV-LVA (`100,000 + mvvLva`), Killer 0/1 when `ply < 64` and quiet (`90,000`/`80,000`), History `historyTable[us][m.start][m.end]` (capped `< 70,000`).
     - Before calling `board->makeMove(m)`, save `bool isQuiet = board->isSquareEmpty(m.end) && !m.isEnPassant && m.targetPromotion == '\0';`.
     - PVS + LMR loop: full window for `moveIndex == 0`; for `moveIndex > 0`, apply LMR (`depth >= 3 && moveIndex >= 3 && !inCheck && isQuiet`, `reduction = 1 + (moveIndex > 6 ? 1 : 0)`) at `[-alpha - 1, -alpha]`, re-search full-depth zero-window if needed, and re-search full window `[-beta, -alpha]` if `score > alpha && score < beta`.
     - On beta cutoff (`score >= beta`), if `isQuiet && ply < 64`, shift `killerMoves[ply]` and add `depth * depth` to `historyTable[us][m.start][m.end]`.
     - Store result in `tt.store(...)` using `TT_UPPERBOUND` (`bestScore <= origAlpha`), `TT_LOWERBOUND` (`bestScore >= beta`), else `TT_EXACT`.
   - Update `getBestMove(Board* boardIn, Colors color)` to run Iterative Deepening (`for (int d = 1; d <= std::max(1, DEPTH); ++d)`), clearing `killerMoves` and `historyTable` at the start of `getBestMove`.
3. Add a mate-in-2 test (`setDepth(4)`) to `src/tests/unit/TestSearch.cpp`.
4. Do NOT use `INT_MIN` for alpha, do NOT check `isSquareEmpty(m.end)` after `makeMove(m)`, and do NOT leave compiler warnings.

Verification & Done Criteria:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 4
Build must succeed with 0 warnings, all Catch2 tests (including mate-in-2 in `TestSearch`) must PASS, and all 6 perft depth 4 positions must PASS.
```

---

### Task 6 (Sub-Phase 4.1): `Score` Struct, Phase Formula & PeSTO PSQTs
- [ ] Create `src/core/Evaluation.h` and `src/core/Evaluation.cpp` with tapered `Score`, PeSTO `{mg, eg}` PSQTs, and material+PSQT `Evaluation::evaluate`.

```text
Objective: Create Evaluation.h and Evaluation.cpp implementing the tapered Score struct, game-phase interpolation, PeSTO middlegame/endgame PSQTs, and side-to-move Evaluation::evaluate().

Allowed Files (Strict Scope):
- Read: src/core/ChessTypes.h, src/core/Bitboard.h, src/core/Board.h
- Create: src/core/Evaluation.h, src/core/Evaluation.cpp
- FORBIDDEN: Do NOT edit Board.*, ChessAI.*, Game.*, UI files, CMakeLists.txt, or PieceSquareTables.inc.

Existing Context / Interfaces to Use:
- `CMakeLists.txt` automatically globs `src/core/*.cpp` into both `ChessEngine` and `ChessEngineTests`.
- `Board` exposes `getSideToMove() const`, `getPieceBB(PieceTypes) const`, and `getOccupied(Colors) const`.
- `BitboardUtils::popLSB(Bitboard&)` (`src/core/Bitboard.h`) extracts square indices (`0..63`, BERF where `A8=0..H8=7`, `A1=56..H1=63`).

Step-by-Step Implementation Rules:
1. In `src/core/Evaluation.h`:
   - Define `struct Score { int mg = 0; int eg = 0; Score operator+(const Score& o) const; Score operator-(const Score& o) const; Score operator*(int f) const; };` (plus `+=` / `-=` helpers if desired).
   - Define `inline int interpolate(Score s, int phase)` clamping `phase` to `[0, 24]` and returning `(s.mg * phase + s.eg * (24 - phase)) / 24;`.
   - Declare `namespace Evaluation { int evaluate(const Board& board); }`.
2. In `src/core/Evaluation.cpp`:
   - Define base material `Score` array: Pawn `{100, 130}`, Knight `{320, 325}`, Bishop `{330, 340}`, Rook `{500, 515}`, Queen `{900, 930}`, King `{0, 0}`.
   - Define phase weights (`Knight=1, Bishop=1, Rook=2, Queen=4`, `TotalPhase=24`).
   - Define `Score PSQT[6][64]` in BERF orientation (Rank 8 at indices `0..7`, Rank 1 at indices `56..63`). Do NOT `#include "PieceSquareTables.inc"`.
   - Implement `Evaluation::evaluate(const Board& board)`:
     - Loop `pt` from `PAWN` to `KING`, extract `whiteBB = board.getPieceBB(pt) & board.getOccupied(WHITE)` and `blackBB = board.getPieceBB(pt) & board.getOccupied(BLACK)`.
     - For White pieces on `sq`: add `Material[pt] + PSQT[pt][sq]` and add `PhaseWeight[pt]` to `phase`.
     - For Black pieces on `sq`: subtract `Material[pt] + PSQT[pt][sq ^ 56]` and add `PhaseWeight[pt]` to `phase`.
     - Compute `int eval = interpolate(total, phase);` and return `(board.getSideToMove() == WHITE) ? eval : -eval;`.
3. Do NOT call non-const `board.getFen()` on `const Board& board`, and do NOT leave compiler warnings.

Verification & Done Criteria:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
Build must succeed with 0 warnings and all existing Catch2 tests must PASS.
```

---

### Task 7 (Sub-Phase 4.2): Positional Evaluation Terms & `TestEval.cpp`
- [ ] Add bishop pair, doubled/isolated/passed pawns, and rook open/semi-open file terms to `Evaluation.cpp` and verify with `TestEval.cpp`.

```text
Objective: Add pawn structure, bishop pair, passed pawn, and rook open/semi-open file evaluation terms to Evaluation.cpp and create TestEval.cpp.

Allowed Files (Strict Scope):
- Read: src/core/Evaluation.h, src/core/Bitboard.h, src/core/Board.h, src/core/ChessTypes.h
- Read/Edit: src/core/Evaluation.cpp
- Create: src/tests/unit/TestEval.cpp
- FORBIDDEN: Do NOT edit Board.*, ChessAI.*, Game.*, UI files, or CMakeLists.txt.

Existing Context / Interfaces to Use:
- BERF file masks: `constexpr Bitboard FILE_A = 0x0101010101010101ULL;`, `FILE_MASKS[f] = FILE_A << f` for `f = 0..7`.
- `rank = sq / 8`, `file = sq % 8`. White advancement rank `advRank = 7 - (sq / 8)`; Black advancement rank `advRank = sq / 8`.
- `BitboardUtils::countSetBits(Bitboard)` is defined in `src/core/Bitboard.h`.

Step-by-Step Implementation Rules:
1. In `src/core/Evaluation.cpp`, inside `Evaluation::evaluate(const Board& board)`, add White minus Black positional `Score` terms:
   - Bishop pair: `Score{30, 50}` when `BitboardUtils::countSetBits(bishops) >= 2`.
   - Doubled pawns: `Score{-15, -25}` per extra pawn when `countSetBits(friendlyPawns & FILE_MASKS[file]) > 1`.
   - Isolated pawns: `Score{-20, -20}` when adjacent files `(file > 0 ? FILE_MASKS[file - 1] : 0ULL) | (file < 7 ? FILE_MASKS[file + 1] : 0ULL)` have zero friendly pawns.
   - Passed pawns: if no enemy pawns exist on the same or adjacent files ahead of the pawn, add `PassedPawnBonus[advRank]` (e.g. `{0,0}, {5,10}, {10,20}, {20,40}, {35,70}, {60,120}, {100,200}, {0,0}`).
   - Rook open/semi-open files: `Score{25, 10}` if `((whitePawns | blackPawns) & FILE_MASKS[file]) == 0`, else `Score{15, 10}` if `(friendlyPawns & FILE_MASKS[file]) == 0`.
2. Create `src/tests/unit/TestEval.cpp` (`#include <catch2/catch_test_macros.hpp>`) asserting:
   - Starting position (`Chess::startingFen`): `std::abs(Evaluation::evaluate(board)) <= 25`.
   - Passed pawn on 7th rank (`"8/4P3/8/8/8/8/k7/7K w - - 0 1"`): `Evaluation::evaluate(board) > 300` and strictly greater than same pawn on 2nd rank (`"8/8/8/8/8/8/k3P3/7K w - - 0 1"`).
   - Bishop pair (`"4k3/8/8/8/8/8/2BB4/4K3 w - - 0 1"`) > Bishop + Knight (`"4k3/8/8/8/8/8/2BN4/4K3 w - - 0 1"`).
3. Guard file shifts against `file == 0` and `file == 7` out-of-bounds shifts. Leave 0 warnings.

Verification & Done Criteria:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
Build must succeed with 0 warnings and all Catch2 tests (including `TestEval`) must PASS.
```

---

### Task 8 (Sub-Phase 4.3): Wire `Evaluation::evaluate` into `ChessAI`
- [ ] Replace `ChessAI`'s legacy evaluation helpers (including `// TODO` stub) with `Evaluation::evaluate(*board)`.

```text
Objective: Wire Evaluation::evaluate(*board) into ChessAI and remove all legacy evaluation helper methods and TODO stubs.

Allowed Files (Strict Scope):
- Read: src/core/Evaluation.h
- Read/Edit: src/core/ChessAI.h, src/core/ChessAI.cpp
- FORBIDDEN: Do NOT edit Board.*, Evaluation.*, Game.*, UI files, or CMakeLists.txt.

Existing Context / Interfaces to Use:
- `Evaluation::evaluate(const Board& board)` returns a score from the side-to-move's perspective (`+` = side to move is ahead).
- `ChessAI::negamaxPVS` and `ChessAI::quiescenceSearch` use side-to-move perspective (Negamax).
- `ChessAI::calculateProtectionScore` (`src/core/ChessAI.cpp:580`) contains a `// TODO` stub.

Step-by-Step Implementation Rules:
1. In `src/core/ChessAI.cpp`:
   - `#include "core/Evaluation.h"`.
   - Update `evaluateSideToMove(Board* board)` (and `evaluateBoard(Board* board)` if still called for logging in `getBestMove`) to call `Evaluation::evaluate(*board)` directly.
   - Remove legacy helpers: `calculateMaterialScore`, `isEndgame`, `calculateMobilityScore`, `calculateProtectionScore`, `calculateCheckScore`, `calculateEndgameScore`.
2. In `src/core/ChessAI.h`:
   - Remove the declarations of the six deleted legacy evaluation helpers.
3. Do NOT leave any `// TODO` comments or compiler warnings.

Verification & Done Criteria:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 4
Build must succeed with 0 warnings, all Catch2 tests must PASS, and all 6 perft depth 4 positions must PASS.
```

---

### Task 9 (Sub-Phase 5.1): `SearchPool` Lazy SMP Multithreading
- [ ] Add external TT & stop-flag support to `ChessAI` and create `SearchPool.h/.cpp` for Lazy SMP worker threads.

```text
Objective: Add shared-TT and atomic stop-flag support to ChessAI and create SearchPool for Lazy SMP multi-threaded search.

Allowed Files (Strict Scope):
- Read: src/core/TranspositionTable.h, src/core/Board.h
- Read/Edit: src/core/ChessAI.h, src/core/ChessAI.cpp
- Create: src/core/SearchPool.h, src/core/SearchPool.cpp
- FORBIDDEN: Do NOT edit Game.*, UI files, src/main.cpp, or CMakeLists.txt.

Existing Context / Interfaces to Use:
- `TranspositionTable::resize(size_t numEntries)` and `clear()` exist from Task 2.
- `Board(const std::string&)` / `Board(const char*)` constructs an isolated board from `rootBoard.getFenString()`.
- `Game.cpp` calls `ChessAI::getBestMove(Board* boardIn, Colors color)`—this must remain working.

Step-by-Step Implementation Rules:
1. In `src/core/ChessAI.h` and `src/core/ChessAI.cpp`:
   - Support optional `TranspositionTable* activeTT` (defaulting to `&this->tt` when `externalTT == nullptr`) and `std::atomic<bool>* stopFlag` (checked every 2048 nodes in `negamaxPVS`, aborting cleanly if `*stopFlag == true`).
   - Add `Move searchPosition(Board& board, int maxDepth, TranspositionTable* externalTT, std::atomic<bool>* stopFlag, int threadId, bool printInfo);` while keeping `getBestMove(Board*, Colors)` working.
2. Create `src/core/SearchPool.h` and `src/core/SearchPool.cpp`:
   - Own `std::vector<std::thread> workers`, `std::atomic<bool> stopFlag{false}`, and `TranspositionTable sharedTT`.
   - Implement `setHashMB(size_t mb)`, `clearTT()`, `stop()`, `~SearchPool()` (must join all `workers`).
   - Implement `Move startSearch(const Board& rootBoard, int maxDepth, int moveTimeMs, int numThreads)`:
     - Join prior workers first; reset `stopFlag = false`.
     - Spawn `std::max(1, numThreads)` threads; each thread constructs its own `Board localBoard(rootBoard.getFenString().c_str())` and local `ChessAI`, calling `searchPosition(...)` with `&sharedTT` and `&stopFlag`.
     - Thread 0 monitors `moveTimeMs` via `std::chrono::steady_clock` (if `> 0`), prints UCI `info depth <d> score cp <s> nodes <n> pv <move>` lines flushed with `std::endl` when `printInfo` is true, sets `stopFlag = true` when finished, and returns Thread 0's `bestMove` after joining all helpers.
3. Never share a non-const `Board&` across threads, and never resize `sharedTT` while workers are running.

Verification & Done Criteria:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
Build must succeed with 0 warnings and all Catch2 tests must PASS.
```

---

### Task 10 (Sub-Phase 5.2): UCI Protocol Handler & `src/main.cpp --uci`
- [ ] Create `src/core/UCI.h/.cpp` implementing the UCI protocol loop and wire `--uci` into `src/main.cpp`.

```text
Objective: Implement the UCI protocol handler in UCI.h/.cpp and add the --uci CLI flag to src/main.cpp.

Allowed Files (Strict Scope):
- Read: src/core/SearchPool.h, src/core/Board.h, src/core/Move.h, src/core/Logger.h
- Create: src/core/UCI.h, src/core/UCI.cpp
- Read/Edit: src/main.cpp
- FORBIDDEN: Do NOT edit Game.*, UI files, PerfTest.*, or CMakeLists.txt.

Existing Context / Interfaces to Use:
- `Board` constructor logs ASCII boards to `stdout` via `Logger`. Call `Logger::disable();` at the very start of `UCI::loop()`.
- BERF UCI square conversion: `file = str[0] - 'a'`, `rank = '8' - str[1]`, `sq = (Squares)(rank * 8 + file)`.
- `main.cpp` currently handles `--perft`, `--fen`, and `--help`.

Step-by-Step Implementation Rules:
1. Create `src/core/UCI.h` and `src/core/UCI.cpp` defining `namespace UCI { void loop(); }`:
   - Call `Logger::disable();` immediately.
   - Maintain `Board board(Chess::startingFen);`, `SearchPool pool;`, `int threads = 1;`.
   - Read `std::cin` with `std::getline` and handle: `uci` (print `id name ChessEngine`, `id author Edward Koch`, `Threads` spin 1..64, `Hash` spin 1..4096, `uciok`), `isready` (`readyok`), `ucinewgame`, `setoption name Threads value <N>`, `setoption name Hash value <MB>`, `position startpos [moves ...]` / `position fen <6-tokens> [moves ...]`, `go [depth D] [movetime MS] [wtime W] [btime B] [winc WI] [binc BI]` (printing `bestmove <uci>`), `stop`, `quit`.
   - Flush every UCI output line with `std::endl`.
2. In `src/main.cpp`:
   - `#include "core/UCI.h"`.
   - Add `else if (arg1 == "--uci") { UCI::loop(); return 0; }` and document `--uci` in `printUsage()`.

Verification & Done Criteria:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  "uci`nisready`nquit" | .\build\Release\ChessEngine.exe --uci
  "position startpos moves e2e4`ngo depth 4`nquit" | .\build\Release\ChessEngine.exe --uci
Build must succeed with 0 warnings, and stdout must contain `uciok`, `readyok`, and `bestmove <move>` with zero ASCII board output.
```

---

### Task 11 (Sub-Phase 5.3): GitHub Actions CI Workflow
- [ ] Create `.github/workflows/ci.yml` to build and run `ChessEngineTests` and `--perft 4` on Ubuntu and Windows.

```text
Objective: Create .github/workflows/ci.yml for automated Ubuntu and Windows CI builds, unit tests, and perft depth 4 verification.

Allowed Files (Strict Scope):
- Create: .github/workflows/ci.yml
- FORBIDDEN: Do NOT edit any C++ source files, headers, or CMakeLists.txt.

Existing Context / Interfaces to Use:
- `windows-latest` outputs `build\Release\ChessEngineTests.exe` and `build\Release\ChessEngine.exe`.
- `ubuntu-latest` outputs `./build/ChessEngineTests` and `./build/ChessEngine` and requires X11/OpenGL/udev/freetype headers for SFML 2.6.1.

Step-by-Step Implementation Rules:
1. Create `.github/workflows/ci.yml` triggered on `push` and `pull_request` to `main`:
   - `ubuntu-latest` job: `actions/checkout@v4`, `sudo apt-get update && sudo apt-get install -y libx11-dev libxrandr-dev libxcursor-dev libxi-dev libudev-dev libgl1-mesa-dev libfreetype-dev`, `cmake -B build -S . -DCMAKE_BUILD_TYPE=Release`, `cmake --build build --parallel`, `./build/ChessEngineTests`, `./build/ChessEngine --perft 4`.
   - `windows-latest` job: `actions/checkout@v4`, `cmake -B build -S . -DCMAKE_BUILD_TYPE=Release`, `cmake --build build --config Release --parallel`, `.\build\Release\ChessEngineTests.exe`, `.\build\Release\ChessEngine.exe --perft 4`.

Verification & Done Criteria:
Run local regression in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 4
All unit tests and all 6 perft depth 4 positions must PASS.
```
