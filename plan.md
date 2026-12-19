# ChessEngine Architectural Upgrade Plan & AI Execution Roadmap

## Completed Summary

The following foundational architecture and Level 1–3.2 milestones are **verified complete** in the codebase (`build/Release/ChessEngine.exe` and `build/Release/ChessEngineTests.exe` compile with 0 warnings under `/W4`, all 94 Catch2 assertions across 6 test cases pass, and Perft depth 1–3 passes at ~2.09M NPS):

* **Build, Tooling & Quality Gates:** `CMakeLists.txt` (C++17, `/W4` / `-Wall -Wextra -Wpedantic`, `ENABLE_SANITIZERS`, SFML 2.6.1, Catch2 v3.5.2), `.clang-format`, and `build.ps1` (with `$LASTEXITCODE` checks and `-CleanApp`) are in place.
* **Bitboard Core & Attack Tables:** `src/core/Bitboard.h/.cpp`, `src/core/Attacks.h/.cpp` (with `Attacks::initAttacks()` idempotency guard), and `src/core/MoveList.h` (`MoveList`, `StateInfo`) are implemented using Big-Endian Rank-File (`A8=0..H1=63`).
* **Bitboard Board State & Move Generation:** `Board` (`src/core/Board.h/.cpp`) maintains `pieceBB[NUM_PIECES]`, `colorBB[2]`, `stateHistory`, and `currentState`, and implements `generatePseudoLegalMoves`, `generateLegalMoves`, `makeMove`, `undoMove`, `isSquareAttacked`, `isInCheck`, `getKingSquare`, `getPieceTypeAt`, `getPieceColorAt`, `getPieceCharAt`, and `isSquareEmpty`.
* **UI & Legacy `Piece*` Decoupling:** `Move` (`src/core/Move.h/.cpp`), `Game` (`src/core/Game.cpp`), `ChessGraphics` (`src/ui/ChessGraphics.cpp`), `Board.h`, and `PerfTest.cpp` are decoupled from `Piece*`; `src/pieces` is removed from `CMakeLists.txt` sources and include directories.
* **Unit & Perft Test Suites:** `TestFen.cpp`, `TestBoardState.cpp`, `TestMoveGen.cpp`, `TestBitboards.cpp`, `TestTT.cpp`, and `TestZobrist.cpp` (`src/tests/unit/`) pass; `PerfTest` (`src/tests/PerfTest.cpp`) passes all 6 standard positions.
* **Transposition Table:** `src/core/TranspositionTable.h/.cpp` implements 16-byte `alignas(16) TTEntry`, `TTFlag`, `packMove`/`unpackMove`, power-of-2 bitmask indexing, `store`/`probe`, and mate-score normalization (`MATE_SCORE = 30000`, `MATE_THRESHOLD = 29000`). Note: `TranspositionTable(size_t size)` has no default argument, so member instances must be initialized with a size (e.g., `tt(1 << 20)`).
* **Zobrist Hashing:** `src/core/Zobrist.h` provides `#pragma once`, C++17 `inline` key tables, and `Zobrist::init()`; `Board` (`src/core/Board.h/.cpp`) maintains `currentState.zobristKey` incrementally in `makeMove()` / `undoMove()` and exposes `computeZobristKey()`, `getZobristKey()`, `getSideToMove()`, and `getPieceBB(PieceTypes)`.

---

## Audit Findings & Guardrails

### Residual Debt & Incomplete Items Flagged During Audit
1. **Incomplete / Buggy Task 4A State (Must Fix in Task 4A-1 & Task 4A-2 Before Task 4B):**
   - `src/core/ChessAI.h` still contains a duplicate `#ifndef CHESS_AI_H ... #endif` block at lines 76–280, plus legacy `class Piece;`, `pvNode`, `RootMoveTask`, `evaluateRootMove`, and `getPsqtModifier(Board*, Piece*)` in lines 1–69.
   - `src/core/ChessAI.cpp:330` still defines `getPsqtModifier(Board*, Piece*)`, and `ChessAI.cpp` line ~380 has `// TODO` in `calculateProtectionScore` (to be removed in Task 8).
   - `Board::generatePseudoLegalMoves` does NOT populate `Move::pieceCaptured` or `Move::piecePromoted` (it only sets `pieceMoved`, `start`, `end`, `targetPromotion`, `isEnPassant`). Because `ChessAI.cpp` checks `m.pieceCaptured != NUM_PIECES || m.piecePromoted != NUM_PIECES`, `quiescenceSearch` currently searches **zero** captures/promotions and `getMvvLvaScore` always returns `0`.
   - `quiescenceSearch` also ignores `inCheck` and `moveList.empty()` (checkmate/stalemate), and `negamax` checks `board->getGameStatus()` and uses `WIN_SCORE` (25000) / `INT_MIN` instead of `MATE_SCORE` (30000) / `-31000`.
2. **Levels 3.3–3.4, 4, and 5 (Not Started):**
   - `ChessAI` still uses two-sided `miniMax` + `std::async` + `board->clone()` and legacy static evaluation.
   - `Evaluation.h/.cpp`, `SearchPool.h/.cpp`, `UCI.h/.cpp`, `TestSearch.cpp`, `TestEval.cpp`, and `.github/workflows/ci.yml` do not exist yet.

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

### Task 4A-1 (Sub-Phase 3.3a-1): Clean `ChessAI.h` & Remove `getPsqtModifier` from `ChessAI.cpp`
- [ ] Overwrite `ChessAI.h` cleanly (single guard, no `Piece*`, no `pvNode`/`RootMoveTask`/`evaluateRootMove`) and remove `getPsqtModifier` from `ChessAI.cpp`.

```text
Objective: Overwrite ChessAI.h with a single clean class declaration (removing the duplicate header block, Piece*, pvNode, RootMoveTask, evaluateRootMove, and getPsqtModifier) and remove getPsqtModifier from ChessAI.cpp.

Allowed Files (Strict Scope):
- Read/Edit: src/core/ChessAI.h, src/core/ChessAI.cpp
- FORBIDDEN: Do NOT edit Board.h, Board.cpp, Game.*, UI files, CMakeLists.txt, or any other functions in ChessAI.cpp.

Existing Context / Interfaces to Use:
- `src/core/ChessAI.h` currently has 280 lines with two `#ifndef CHESS_AI_H` blocks. Use `write_file` with `Overwrite: true` to replace `src/core/ChessAI.h` cleanly.
- `src/core/ChessAI.cpp` lines 323-336 define `int ChessAI::getPsqtModifier(Board* board, Piece* piece)`.

Step-by-Step Implementation Rules:
1. Overwrite `src/core/ChessAI.h` (`Overwrite: true`) with ONLY the following clean header:
   - Single `#ifndef CHESS_AI_H` / `#define CHESS_AI_H` ... `#endif // CHESS_AI_H`.
   - Includes: `<atomic>`, `<vector>`, `"core/ChessTypes.h"`, `"core/EvaluationTypes.h"`, `"core/Move.h"`.
   - Forward declaration: `class Board;` (NO `class Piece;`).
   - `public`: `ChessAI(Colors colorIn, int depthIn);`, `~ChessAI();`, `void setDepth(int strength);`, `Move getBestMove(Board *boardIn, Colors color);`.
   - `private` fields: `int DEPTH;`, `std::atomic<int> nodesSearched;`, `Colors aiPlayer;`, `mvVector lastPV;`.
   - `private` methods: `int evaluateSideToMove(Board* board);`, `int getMvvLvaScore(Board* board, const Move& move) const;`, `int quiescenceSearch(Board* board, int alpha, int beta, int ply);`, `int negamax(Board* board, int depth, int alpha, int beta, int ply);`, `int evaluateBoard(Board* board);`, `int calculateMaterialScore(Board* board);`, `bool isEndgame(Board* board);`, `int calculateMobilityScore(Board* board);`, `int calculateProtectionScore(Board* board);`, `int calculateCheckScore(Board* board);`, `int calculateEndgameScore(Board* board);`.
2. In `src/core/ChessAI.cpp`, delete ONLY `ChessAI::getPsqtModifier(Board* board, Piece* piece)` and its docblock (lines 323-336). Do not touch any other function in `ChessAI.cpp` yet.

Verification & Done Criteria:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
Build must succeed with 0 warnings and all 94 existing Catch2 assertions must PASS.
```

---

### Task 4A-2 (Sub-Phase 3.3a-2): Fix Search Logic in `ChessAI.cpp`
- [ ] Fix `getMvvLvaScore`, `quiescenceSearch`, `negamax`, and `getBestMove` in `src/core/ChessAI.cpp`.

```text
Objective: Fix getMvvLvaScore, quiescenceSearch, negamax, and getBestMove in ChessAI.cpp so captures, promotions, checks, and MATE_SCORE work with Board::generateLegalMoves().

Allowed Files (Strict Scope):
- Read: src/core/Board.h, src/core/EvaluationTypes.h, src/core/MoveList.h, src/core/TranspositionTable.h, src/core/Logger.h
- Read/Edit: src/core/ChessAI.cpp
- FORBIDDEN: Do NOT edit ChessAI.h, Board.h, Board.cpp, Game.*, UI files, CMakeLists.txt, or create TestSearch.cpp yet.

Existing Context / Interfaces to Use:
- IMPORTANT: `Board::generateLegalMoves()` does NOT populate `Move::pieceCaptured` or `Move::piecePromoted` (they remain `NUM_PIECES`). You MUST detect captures via `!board->isSquareEmpty(m.end) || m.isEnPassant` and promotions via `m.targetPromotion != '\0'`.
- `Board::makeMove()` does NOT update `gameStatus`, so terminal states MUST be detected via `moves.empty()` (`board->isInCheck(us) ? (-MATE_SCORE + ply) : 0`), where `MATE_SCORE` (`30000`) is in `src/core/TranspositionTable.h`.

Step-by-Step Implementation Rules:
1. In `src/core/ChessAI.cpp`:
   - Add `#include "core/TranspositionTable.h"` (for `MATE_SCORE`).
   - Fix `getMvvLvaScore(Board* board, const Move& move) const` (lines 42-63):
     - `bool isCap = !board->isSquareEmpty(move.end) || move.isEnPassant;`
     - If `!isCap && move.targetPromotion == '\0'`, return `0`.
     - `int victimValue = move.isEnPassant ? PAWN_SCORE : (!board->isSquareEmpty(move.end) ? PieceScores[board->getPieceTypeAt(move.end)] : 0);`
     - `int aggressorValue = PieceScores[board->getPieceTypeAt(move.start)];`
     - Return `victimValue * 10 - aggressorValue + (move.targetPromotion != '\0' ? QUEEN_SCORE : 0)`.
   - Fix `quiescenceSearch(Board* board, int alpha, int beta, int ply)` (lines 74-134):
     - Increment `nodesSearched`. If `ply >= 64`, return `evaluateSideToMove(board);`.
     - `Colors us = board->getSideToMove(); bool inCheck = board->isInCheck(us);`
     - `MoveList moveList; board->generateLegalMoves(moveList, us);`
     - If `moveList.empty()`, return `inCheck ? (-MATE_SCORE + ply) : 0;`.
     - `int standPat = 0;`
     - If `!inCheck`: `standPat = evaluateSideToMove(board);`; if `standPat >= beta`, return `beta;`; if `standPat > alpha`, `alpha = standPat;`.
     - Collect moves: if `inCheck`, include ALL moves in `moveList`; else include only `!board->isSquareEmpty(m.end) || m.isEnPassant || m.targetPromotion != '\0'`.
     - Sort descending by `getMvvLvaScore(board, m)`.
     - Inside the loop, if `!inCheck && standPat + QUEEN_SCORE + 200 < alpha && m.targetPromotion == '\0'`, `continue;` (delta pruning).
     - Recurse via `board->makeMove(m); int score = -quiescenceSearch(board, -beta, -alpha, ply + 1); board->undoMove();`. Update `alpha`; return `beta` if `score >= beta`.
   - Fix `negamax(Board* board, int depth, int alpha, int beta, int ply)` (lines 136-205):
     - Remove the `board->getGameStatus()` check.
     - If `depth <= 0`, return `quiescenceSearch(board, alpha, beta, ply);`.
     - On `moveList.empty()`, return `board->isInCheck(activeColor) ? (-MATE_SCORE + ply) : 0;` (NOT `WIN_SCORE`).
     - Initialize `int bestScore = -31000;` (NEVER `INT_MIN`).
   - Fix `getBestMove(Board* boardIn, Colors color)` (lines 208-270):
     - Initialize `int bestScore = -31000; int alpha = -31000; int beta = 31000;` (NEVER `INT_MIN`).
     - Pass `std::max(0, DEPTH - 1)` to `negamax`.
2. Do NOT leave compiler warnings under `/W4`.

Verification & Done Criteria:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 3
Build must succeed with 0 warnings, all 94 existing Catch2 assertions must PASS, and all 6 perft depth 3 positions must PASS.
```

---

### Task 4B (Sub-Phase 3.3b): Create `TestSearch.cpp` Unit Tests
- [ ] Create `src/tests/unit/TestSearch.cpp` to verify mate-in-1 and capture search behavior.

```text
Objective: Create Catch2 unit tests in TestSearch.cpp verifying ChessAI finds mate-in-1 and captures an undefended queen.

Allowed Files (Strict Scope):
- Read: src/core/ChessAI.h, src/core/Board.h, src/core/Move.h, src/core/ChessTypes.h
- Create: src/tests/unit/TestSearch.cpp
- FORBIDDEN: Do NOT edit Board.*, ChessAI.*, Game.*, UI files, or CMakeLists.txt.

Existing Context / Interfaces to Use:
- `ChessAI(Colors colorIn, int depthIn)` and `Move getBestMove(Board* boardIn, Colors color)` are declared in `src/core/ChessAI.h`.
- `CMakeLists.txt` automatically globs `src/tests/unit/*.cpp`.

Step-by-Step Implementation Rules:
1. Create `src/tests/unit/TestSearch.cpp` (`#include <catch2/catch_test_macros.hpp>`) with two `SECTION`s:
   - Mate-in-1: load `"r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4"`, run `ChessAI ai(WHITE, 2); Move best = ai.getBestMove(&board, WHITE);`, and `REQUIRE(best.start == H5); REQUIRE(best.end == F7);`.
   - Capture undefended queen: load `"4k3/8/8/3q4/8/8/3R4/4K3 w - - 0 1"`, run `ChessAI ai(WHITE, 2); Move best = ai.getBestMove(&board, WHITE);`, and `REQUIRE(best.start == D2); REQUIRE(best.end == D5);`.
2. Do NOT leave compiler warnings under `/W4`.

Verification & Done Criteria:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
Build must succeed with 0 warnings and all Catch2 assertions (including `TestSearch`) must PASS.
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
   - Add members: `TranspositionTable tt{1 << 20};` (note: `TranspositionTable` constructor requires a size argument), `uint16_t killerMoves[64][2]{};`, `int historyTable[2][64][64]{};`.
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
