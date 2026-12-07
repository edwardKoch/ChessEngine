# ChessEngine Architectural Upgrade Plan & AI Execution Roadmap

## 1. Current State Summary & Codebase Audit

**Last Audited:** 2026-12-06  
**Build Status:** `ChessEngine.exe` and `ChessEngineTests.exe` are built in `build/Release/` (`CMakeLists.txt` configured with `/W4` / `-Wall -Wextra -Wpedantic`, `ENABLE_SANITIZERS`, SFML 2.6.1, Catch2 v3.5.2; `src/pieces/*.cpp` excluded from compilation).  
**Test & Benchmark Baseline:**
- `ChessEngineTests.exe`: **32 assertions in 4 test cases** pass (`TestFen.cpp`, `TestBoardState.cpp`, `TestMoveGen.cpp`, `TestBitboards.cpp`).
- `ChessEngine.exe --perft 4`: All 6 positions PASS (**11,024,485 nodes** in 5.834s, **1,889,695 NPS** using bitboard move generation and bitboard `makeMove`/`undoMove`).
- `ChessEngine.exe --perft` (Depth 5 Gold Standard, recorded in `README.md`): All 6 positions PASS (**480,105,445 nodes** in 255.322s, **1,880,391 NPS**, up from `71,875` NPS legacy baseline).

### Task & Level Reconciliation Matrix

| Phase / Task | Status | Verified Reality in Codebase |
| :--- | :--- | :--- |
| **Level 1.1: CMakeLists, Warnings, Sanitizers, `.clang-format`** | **Completed & Verified** | `CMakeLists.txt` has `/W4`, `-Wall -Wextra -Wpedantic`, `ENABLE_SANITIZERS`, Catch2 v3.5.2, and `ChessEngineTests`. `.clang-format` exists at repo root (`LLVM`, `IndentWidth: 4`, `ColumnLimit: 120`, `c++17`). `build.ps1` checks `$LASTEXITCODE` on configure and build. |
| **Level 1.2: Memory Leak Cleanup (`Board`, `Fen`)** | **Completed & Verified** | `Board::~Board()` (`src/core/Board.cpp:55-63`) frees `charBoard`; `Piece* board[64]` is removed; `Fen.cpp` has no raw `new`/`delete`; orphaned `getZobristKey()`/`computeZobristKey()` declarations removed from `Board.h`. Minor residual: unused `uint64_t zobristKey;` remains at `Board.h:293`. |
| **Level 1.3: Unit Testing Suite (`src/tests/unit/`)** | **Completed & Verified** | `TestFen.cpp`, `TestBoardState.cpp`, `TestMoveGen.cpp` (en passant `e5xd6`, check-blocked castling, pinned rook), and `TestBitboards.cpp` (piece/king/attack queries) all pass (32 assertions in 4 test cases). |
| **Task R1–R3: Pre-2.3 Remediation** | **Completed & Verified** | `Board` initializes `pieceBB{}`, `colorBB{}`, `currentState{0, INVALID, 0, NUM_PIECES, 0ULL}` (`Board.cpp:32-34, 80-81`); `Attacks::initAttacks()` has `static bool initialized` guard (`Attacks.cpp:36-39`); `build.ps1` checks `$LASTEXITCODE`; `.clang-format` added; `TestMoveGen.cpp` & `TestBitboards.cpp` implemented. |
| **Level 2.1: Bitboard Primitives & Build Integration** | **Completed & Verified** | `Bitboard.h/.cpp`, `Attacks.h/.cpp`, `MoveList.h` compile cleanly, use BERF (`A8=0, H1=63`), define `StateInfo`, and guard `Attacks::initAttacks()`. |
| **Level 2.2: Board Bitboard State & Attack Queries** | **Completed & Verified** | `pieceBB`, `colorBB`, `isSquareAttacked`, `isInCheck`, `getKingSquare`, `getPieceTypeAt`, `getPieceColorAt`, `getPieceCharAt` implemented in `Board` and covered by `TestBitboards.cpp`. |
| **Level 2.3: Bitboard MoveGen & Adapter Bridge** | **Completed & Verified** | `generatePseudoLegalMoves` (`Board.cpp:344`) and `generateLegalMoves` (`Board.cpp:565`) implemented; `calculateAllMoves` (`Board.cpp:913-930`) populates `whiteMoves`/`blackMoves` from `generateLegalMoves`. |
| **Level 2.4: Bitboard `makeMove` / `undoMove`** | **Completed & Verified** | `Board::makeMove` (`Board.cpp:1028-1106`) and `Board::undoMove` (`Board.cpp:1112`) update `pieceBB`/`colorBB` and `stateHistory`/`currentState` without heap allocations. |
| **Level 2.5: Decouple `Move`, `Game`, `ChessGraphics`** | **Mostly Completed (Minor Residual Debt)** | `Move.h`, `Board.h`, `Game.cpp` (`selectedSquare`), and `ChessGraphics.cpp` are decoupled from `Piece*`, and `CMakeLists.txt` no longer compiles `src/pieces/*.cpp`. **Residual debt:** `ChessAI.h:24` (`class Piece;`), `ChessAI.cpp:18,522` (`#include "pieces/Piece.h"`, `getPsqtModifier(Board*, Piece*)`), `PerfTest.cpp:15` (`#include "pieces/Piece.h"`), `CMakeLists.txt:57,74` (`src/pieces` include dir), and unimplemented legacy private declarations in `Board.h:333-360` (`movePiece`, `checkEnPassant`, `checkCastling`, `promotePawn`, `clearAllConditions`). |
| **Level 2.6: Gold Standard Perft & NPS Gate** | **Completed & Verified** | Depth 5 Gold Standard recorded in `README.md` (`480,105,445` nodes in `255.322`s = `1,880,391` NPS); Depth 4 verified at `11,024,485` nodes in `5.834`s (`1,889,695` NPS). |
| **Level 3: Search Optimization (TT, QSearch, PVS, NMP, LMR)** | **Not Started** | Standalone `TranspositionTable.h/.cpp` (`TranspositionEntry`, not 16-byte `TTEntry`) and `Zobrist.h` exist but are unintegrated. `ChessAI` still uses fixed-depth `miniMax` + `std::async` + `board->clone()` (`ChessAI.cpp:88-108`). |
| **Level 4: Tapered Evaluation** | **Not Started** | `EvaluationTypes.h` and `PieceSquareTables.inc` are the original static tables; `Evaluation.h/.cpp` and `TestEval.cpp` do not exist. `ChessAI::getPsqtModifier` and `ChessAI::calculateProtectionScore` return `0`. |
| **Level 5: Lazy SMP, UCI Protocol & CI** | **Not Started** | No `SearchPool.*`, `UCI.*`, `--uci` flag in `main.cpp`, or `.github/workflows/ci.yml` exist. |

### Root Causes of Prior Agent Failures
1. **Orphaned Declarations & Uninitialized Struct Fields:** Agents added `getZobristKey()`/`computeZobristKey()` to `Board.h` without defining them in `Board.cpp`, and left `StateInfo` POD fields uninitialized.
2. **Shallow Placeholder Tests:** Agents wrote tests in `TestMoveGen.cpp` that pass trivially without exercising move generation or move execution.
3. **Dual-State Desynchronization:** `Board` currently holds both `Piece* board[64]` and `pieceBB[]`/`colorBB[]`, but `makeMove()` only updates `Piece* board[64]`.
4. **Monolithic Prompts:** Levels 3, 4, and 5 were each written as one large prompt touching 4–6 files simultaneously, which exceeds reliable single-turn execution for smaller models.
5. **Broken Prompt Formatting & CLI Flags:** Prior prompts contained auto-capitalized C++ keywords (`Enum`, `Struct`, `Uint64_t`, `Return`, `Void`) and wrong PowerShell flags (`--CleanApp` instead of `-CleanApp`).

---

## 2. Mandatory Conventions & Coordinate System

All agents MUST follow these exact conventions:
* **Square Indexing:** Big-Endian Rank-File (BERF) matching `src/core/ChessTypes.h`:
  - `A8 = 0, B8 = 1, ..., H8 = 7`
  - `A1 = 56, B1 = 57, ..., H1 = 63`, `INVALID = 64`
* **Bitboard Layout:** Bit `sq` is `(1ULL << sq)`.
  - `Rank 8 = 0x00000000000000FFULL`, `Rank 7 = 0x000000000000FF00ULL`
  - `Rank 2 = 0x00FF000000000000ULL`, `Rank 1 = 0xFF00000000000000ULL`
  - `File A = 0x0101010101010101ULL`, `File H = 0x8080808080808080ULL`
* **Enums (`src/core/ChessTypes.h`):**
  - `Colors`: `WHITE = 0`, `BLACK = 1` (enemy: `(color == WHITE) ? BLACK : WHITE` or `Chess::enemy[color]`)
  - `PieceTypes`: `PAWN = 0, KNIGHT = 1, BISHOP = 2, ROOK = 3, QUEEN = 4, KING = 5, NUM_PIECES = 6`
* **Windows Build Command (ALWAYS use this exact sequence):**
  ```powershell
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  ```

---

## 3. Remediation Tasks (COMPLETED)

### Task R1: Fix Orphaned Board Declarations, Uninitialized StateInfo & Attack Init Guard [COMPLETED]
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/Board.h, src/core/Board.cpp, src/core/Attacks.cpp, src/core/MoveList.h, src/core/Zobrist.h
- Allowed to modify: src/core/Board.h, src/core/Board.cpp, src/core/Attacks.cpp
- FORBIDDEN: Do NOT modify src/ui/*, src/core/Game.*, src/core/ChessAI.*, src/pieces/*, or CMakeLists.txt.

EXACT CONTEXT:
- src/core/Board.h lines 169 & 173 declare `uint64_t getZobristKey();` and `uint64_t computeZobristKey();` with no definitions in Board.cpp.
- src/core/MoveList.h defines:
  struct StateInfo {
      uint8_t castlingRights;
      Squares epSquare;
      int fiftyMoveRule;
      PieceTypes capturedPiece;
      uint64_t zobristKey;
  };
- src/core/Board.cpp constructor initializes `charBoard` and `fen` but does not initialize `zobristKey(0ULL)` or `currentState{}` in the member initializer list.

STEP-BY-STEP INSTRUCTIONS:
1. In `src/core/Board.h`:
   - Remove the unimplemented declarations `uint64_t getZobristKey();` and `uint64_t computeZobristKey();` and unused member `uint64_t zobristKey;` (Zobrist hashing will be added cleanly in Level 3.2).
2. In `src/core/Board.cpp`:
   - Remove `#include "Zobrist.h"` if unused.
   - In `Board::Board(const char *fenString)` initializer list, initialize `pieceBB{}`, `colorBB{}`, and `currentState{0, INVALID, 0, NUM_PIECES, 0ULL}`.
   - In `Board::initializeBoard()`, explicitly set:
     `currentState.capturedPiece = NUM_PIECES;`
     `currentState.zobristKey = 0ULL;`
3. In `src/core/Attacks.cpp`:
   - Add `static bool initialized = false;` inside `Attacks::initAttacks()`. At the top of `initAttacks()`, add `if (initialized) return; initialized = true;` so repeated `Board` constructions do not recompute attack tables.

ANTI-PATTERN GUARDRAILS:
- Do NOT leave `// TODO` comments or stub functions.
- Do NOT introduce any compiler warnings under `/W4`.

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 3
All builds, unit tests, and perft depth 3 tests must PASS with 0 warnings.
```

### Task R2: Harden `build.ps1` Exit Codes & Add `.clang-format` [COMPLETED]
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: build.ps1, AGENTS.md
- Allowed to modify: build.ps1
- Allowed to create: .clang-format
- FORBIDDEN: Do NOT modify any C++ source files or CMakeLists.txt.

EXACT CONTEXT:
- `build.ps1` runs `& $CMakePath @CMakeArgs` and `& $CMakePath --build build --config $Configuration` without checking `$LASTEXITCODE`, causing it to print "Build complete!" even when MSBuild fails.
- `.clang-format` is missing from the repository root.

STEP-BY-STEP INSTRUCTIONS:
1. In `build.ps1`:
   - Immediately after `& $CMakePath @CMakeArgs`, add:
     `if ($LASTEXITCODE -ne 0) { Write-Error "CMake configuration failed with exit code $LASTEXITCODE"; exit $LASTEXITCODE }`
   - Immediately after `& $CMakePath --build build --config $Configuration`, add:
     `if ($LASTEXITCODE -ne 0) { Write-Error "Build failed with exit code $LASTEXITCODE"; exit $LASTEXITCODE }`
2. Create `.clang-format` in the repository root with:
   BasedOnStyle: LLVM
   IndentWidth: 4
   ColumnLimit: 120
   Standard: c++17

ANTI-PATTERN GUARDRAILS:
- Do NOT change the script parameters (`-Configuration`, `-Clean`, `-CleanApp`).
- Do NOT reformat existing C++ files in this task.

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
Confirm exit code is 0 and `build/Release/ChessEngine.exe` is produced.
```

### Task R3: Fix Shallow `TestMoveGen.cpp` & Add Bitboard Query Unit Tests [COMPLETED]
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/tests/unit/TestMoveGen.cpp, src/core/Board.h, src/core/Move.h, src/core/ChessTypes.h
- Allowed to modify: src/tests/unit/TestMoveGen.cpp
- Allowed to create: src/tests/unit/TestBitboards.cpp
- FORBIDDEN: Do NOT modify any files in src/core/, src/pieces/, src/ui/, or CMakeLists.txt (CMake globs `src/tests/unit/*.cpp` automatically).

EXACT CONTEXT:
- `Board::getAllMoves(Colors)` returns `mvVector*` (`std::vector<Move>*`).
- `Move` has public members `Squares start`, `Squares end`, `bool isEnPassant`, `char targetPromotion`.
- `Board` exposes:
  `PieceTypes getPieceTypeAt(Squares sq) const;`
  `Colors getPieceColorAt(Squares sq) const;`
  `char getPieceCharAt(Squares sq) const;`
  `bool isSquareEmpty(Squares sq) const;`
  `bool isSquareAttacked(Squares sq, Colors byColor) const;`
  `bool isInCheck(Colors color) const;`
  `Squares getKingSquare(Colors color) const;`

STEP-BY-STEP INSTRUCTIONS:
1. Rewrite `src/tests/unit/TestMoveGen.cpp` to test real move generation and execution:
   - SECTION("En-passant capture removes enemy pawn"):
     Load `"rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 3"`.
     Search `board.getAllMoves(WHITE)` for a move with `start == E5 && end == D6`.
     `REQUIRE` that such a move exists, call `board.makeMove(epMove)`, and `REQUIRE(board.getCharBoard()[D5] == '-')` and `REQUIRE(board.getCharBoard()[D6] == 'P')`.
   - SECTION("Castling blocked when king is in check"):
     Load `"4k3/8/8/8/8/8/4r3/R3K2R w KQ - 0 1"` (White king on E1 in check from Black rook on E2).
     Iterate `board.getAllMoves(WHITE)` and `REQUIRE` no move has `start == E1 && (end == G1 || end == C1)`.
   - SECTION("Pinned piece cannot move off pin line"):
     Load `"4k3/8/8/8/8/8/4r3/4R2K w - - 0 1"` (or `"4k3/8/8/8/4r3/8/4R3/4K3 w - - 0 1"` — White rook on E2 pinned to White king on E1 by Black rook on E4).
     Iterate `board.getAllMoves(WHITE)` and `REQUIRE` no move has `start == E2 && (end == D2 || end == F2)`.
2. Create `src/tests/unit/TestBitboards.cpp` testing:
   - Starting FEN: `getKingSquare(WHITE) == E1`, `getKingSquare(BLACK) == E8`, `getPieceTypeAt(D1) == QUEEN`, `getPieceColorAt(D1) == WHITE`, `isSquareEmpty(E4) == true`, `isInCheck(WHITE) == false`.
   - Attack queries on `"4k3/8/8/8/4r3/8/8/4K3 w - - 0 1"`: `isInCheck(WHITE) == true`, `isSquareAttacked(E1, BLACK) == true`, `isSquareAttacked(D1, BLACK) == false`.

ANTI-PATTERN GUARDRAILS:
- Do NOT write trivial assertions that only check `getGameStatus() == IN_PROGRESS` or initial square characters.
- Do NOT modify `Board.cpp` in this task.

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
All Catch2 assertions in `TestFen`, `TestBoardState`, `TestMoveGen`, and `TestBitboards` must PASS.
```

---

## 4. Level 2 (Sub-Phases 2.3 – 2.6): Bitboard MoveGen & Integration [COMPLETED]

### Sub-Phase 2.3: Bitboard Move Generation & Adapter Bridge [COMPLETED]
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/Board.h, src/core/Board.cpp, src/core/Attacks.h, src/core/Bitboard.h, src/core/MoveList.h, src/core/Move.h, src/core/ChessTypes.h
- Allowed to modify: src/core/Board.h, src/core/Board.cpp
- FORBIDDEN: Do NOT modify src/ui/*, src/core/Game.*, src/core/ChessAI.*, src/pieces/*, or Move.h. Do NOT remove `Piece* board[64]` yet.

EXACT CONTEXT:
- BERF square coordinates: A8=0..H8=7, A1=56..H1=63.
  - White pawns push `-8` (double push `-16` from Rank 2: squares 48..55, `0x00FF000000000000ULL`), promote on Rank 8 (`0..7`).
  - Black pawns push `+8` (double push `+16` from Rank 7: squares 8..15, `0x000000000000FF00ULL`), promote on Rank 1 (`56..63`).
  - Pawn captures: use `Attacks::getPawnAttacks(color, sq) & enemy` (and `& (1ULL << currentState.epSquare)` if `currentState.epSquare != INVALID`).
- Castling rights bits in `currentState.castlingRights`: `1=WK, 2=WQ, 4=BK, 8=BQ`.
  - WK: E1(60)->G1(62), empty F1(61),G1(62), not attacked E1,F1,G1 by BLACK.
  - WQ: E1(60)->C1(58), empty D1(59),C1(58),B1(57), not attacked E1,D1,C1 by BLACK.
  - BK: E8(4)->G8(6), empty F8(5),G8(6), not attacked E8,F8,G8 by WHITE.
  - BQ: E8(4)->C8(2), empty D8(3),C8(2),B8(1), not attacked E8,D8,C8 by WHITE.
- `Move` fields needed by legacy `makeMove` & `PerfTest`: set `m.start`, `m.end`, `m.pieceMoved = board[m.start]`, `m.targetPromotion` (`'Q'`, `'R'`, `'B'`, `'N'` for White; `'q'`, `'r'`, `'b'`, `'n'` for Black; `'\0'` otherwise), `m.isEnPassant`.

STEP-BY-STEP INSTRUCTIONS:
1. In `src/core/Board.h`, declare under `public` (or `private` with friend tests):
   - `void generatePseudoLegalMoves(MoveList& moveList, Colors color) const;`
   - `void generateLegalMoves(MoveList& moveList, Colors color);`
2. In `src/core/Board.cpp`, implement `generatePseudoLegalMoves`:
   - Generate Pawn pushes, double pushes, captures, en-passant, and 4-way promotions (Q, R, B, N).
   - Generate Knight moves using `Attacks::getKnightAttacks(sq) & ~friendly`.
   - Generate Bishop, Rook, Queen moves using `Attacks::getBishopAttacks`, `getRookAttacks`, `getQueenAttacks` masked by `~friendly`.
   - Generate King moves using `Attacks::getKingAttacks(sq) & ~friendly` plus castling checks above.
3. Implement `generateLegalMoves(MoveList& moveList, Colors color)`:
   - For each pseudo-legal move, test legality on a lightweight copy of `pieceBB`/`colorBB` (apply the move's bitboard XORs + EP/castling adjustments on local `Bitboard tmpPieceBB[NUM_PIECES]` and `tmpColorBB[2]`, then check if `color`'s king square is attacked by `color ^ 1`). Only add legal moves to `moveList`.
4. Wire `Board::calculateAllMoves(Colors pieceColor)` (or `Board::getAllMoves(Colors pieceColor)`) to populate `whiteMoves`/`blackMoves` from `generateLegalMoves(legalList, pieceColor)`.
   - Note: `Board::makeMove` currently does not update `pieceBB`/`colorBB` yet (that is Sub-Phase 2.4). To keep `perft` passing during 2.3, either sync `pieceBB`/`colorBB` at the end of `makeMove`/`undoMove` via a helper `syncBitboardsFromBoard()` OR keep `Board::calculateAllMoves` using the bitboard generator only after `pieceBB` is synced.

ANTI-PATTERN GUARDRAILS:
- Do NOT leave `// TODO` or omit underpromotions (R, B, N).
- Do NOT allow pawns on File A to wrap-capture to File H, or File H to File A (use `Attacks::getPawnAttacks`).

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 3
All 11+ unit tests and all 6 perft depth 3 positions MUST output PASSED.
```

### Sub-Phase 2.4: Bitboard `makeMove` / `undoMove` with `StateInfo` Stack [COMPLETED]
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/Board.h, src/core/Board.cpp, src/core/MoveList.h, src/core/Move.h, src/core/ChessTypes.h
- Allowed to modify: src/core/Board.h, src/core/Board.cpp
- FORBIDDEN: Do NOT modify src/ui/*, src/core/Game.*, src/core/ChessAI.*, or src/pieces/*.

EXACT CONTEXT:
- `StateInfo` in `src/core/MoveList.h`:
  `uint8_t castlingRights; Squares epSquare; int fiftyMoveRule; PieceTypes capturedPiece; uint64_t zobristKey;`
- `Board` has `std::vector<StateInfo> stateHistory;` and `StateInfo currentState;`.
- `Board::getCharBoard()` is read by `ChessGraphics` and `TestMoveGen`. Keep `setCharBoard()` updating `charBoard[0..63]` from `getPieceCharAt((Squares)i)` so `charBoard` stays accurate without touching `Piece* board[64]`.

STEP-BY-STEP INSTRUCTIONS:
1. In `Board::makeMove(Move move)`:
   - Push `currentState` onto `stateHistory` and push `move` onto `moveHistory`.
   - Determine `Colors us = fen.activeColor;` and `Colors them = (us == WHITE) ? BLACK : WHITE;`.
   - Determine `PieceTypes pt = getPieceTypeAt(move.start);` and `PieceTypes captured = getPieceTypeAt(move.end);`.
   - Save `currentState.capturedPiece = captured;`, `Squares oldEp = currentState.epSquare;`, `currentState.epSquare = INVALID;`.
   - Update `pieceBB[pt] ^= (1ULL << move.start) | (1ULL << move.end);` and `colorBB[us] ^= (1ULL << move.start) | (1ULL << move.end);`.
   - If `captured != NUM_PIECES`: XOR out `(1ULL << move.end)` from `pieceBB[captured]` and `colorBB[them]`.
   - Handle En Passant (`pt == PAWN && move.end == oldEp`): XOR out enemy pawn at `(us == WHITE ? move.end + 8 : move.end - 8)` from `pieceBB[PAWN]` and `colorBB[them]`.
   - Handle Double Pawn Push (`pt == PAWN && std::abs((int)move.start - (int)move.end) == 16`): set `currentState.epSquare = (Squares)(((int)move.start + (int)move.end) / 2);`.
   - Handle Promotion (`move.targetPromotion != '\0'`): XOR out `(1ULL << move.end)` from `pieceBB[PAWN]` and XOR in `(1ULL << move.end)` to `pieceBB[promoType]`.
   - Handle Castling (`pt == KING && std::abs((int)move.start - (int)move.end) == 2`): XOR move the rook (G1: H1->F1, C1: A1->D1, G8: H8->F8, C8: A8->D8) in `pieceBB[ROOK]` and `colorBB[us]`.
   - Update `currentState.castlingRights` using a 64-entry castling-mask table (or explicit corner/king square checks for E1, A1, H1, E8, A8, H8).
   - Update `currentState.fiftyMoveRule = (pt == PAWN || captured != NUM_PIECES) ? 0 : currentState.fiftyMoveRule + 1;`.
   - Toggle `fen.activeColor = them;` and call `setCharBoard()`.
   - Do NOT call `calculateAllMoves`, `calculateFen`, or `processEndgame` inside `makeMove` during search/perft (or only compute `fen` lazily in `getFenString()`).
2. In `Board::undoMove()`:
   - If `moveHistory.empty()` or `stateHistory.empty()`, return.
   - Pop `Move move = moveHistory.back(); moveHistory.pop_back();`.
   - Toggle `fen.activeColor` back to `us`.
   - Restore `StateInfo prevState = stateHistory.back(); stateHistory.pop_back();`.
   - Reverse promotion, castling, en-passant, capture, and piece movement XORs on `pieceBB` and `colorBB`.
   - Set `currentState = prevState;` and call `setCharBoard()`.
3. Update `Board::setCharBoard()` to populate `charBoard[sq]` using `getPieceCharAt((Squares)sq)` instead of `board[sq]`.
4. Update `Board::checkEndgame()` to use `getAllMoves(fen.activeColor)->empty()` and `isInCheck(fen.activeColor)` instead of `Piece*` check paths.

ANTI-PATTERN GUARDRAILS:
- Do NOT dynamically allocate (`new`/`delete`) inside `makeMove()` or `undoMove()`.
- Do NOT break `Board::getFenString()` or `Board::getGameStatus()` (tests in `TestFen` and `TestBoardState` depend on them).

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 3
All unit tests and all 6 perft depth 3 positions MUST output PASSED, and NPS must increase significantly over the 37,991 NPS baseline.
```

### Sub-Phase 2.5: Decouple `Move`, `Game`, `ChessGraphics` & Retire `src/pieces/*` [COMPLETED — Minor Residual Cleanup Noted Above]
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/Move.h, src/core/Move.cpp, src/core/Game.h, src/core/Game.cpp, src/ui/ChessGraphics.h, src/ui/ChessGraphics.cpp, src/core/Board.h, src/core/Board.cpp, CMakeLists.txt
- Allowed to modify: src/core/Move.h, src/core/Move.cpp, src/core/Game.cpp, src/ui/ChessGraphics.cpp, src/core/Board.h, src/core/Board.cpp, CMakeLists.txt
- FORBIDDEN: Do NOT modify src/tests/PerfTest.* or src/tests/unit/*.

EXACT CONTEXT:
- `ChessGraphics::preparePieces()` and `drawPieces()` read `board->getCharBoard()`. Keep that working.
- `Game.cpp` and `ChessGraphics.cpp` currently inspect `Piece*` for square selection and move highlights.

STEP-BY-STEP INSTRUCTIONS:
1. In `src/core/Move.h` and `Move.cpp`:
   - Remove `#include "pieces/..."` and `class Piece;` forward declaration.
   - Replace `Piece* pieceMoved`, `Piece* pieceCaptured`, `Piece* pieceCastled`, `Piece* piecePromoted` with `PieceTypes pieceMoved`, `PieceTypes pieceCaptured`, `PieceTypes piecePromoted`, `Colors colorMoved` (initialized to `NUM_PIECES` / `WHITE`).
2. In `src/core/Board.h` and `Board.cpp`:
   - Remove `Piece* board[64]`, `WhiteKing`, `BlackKing`, `getPieceAt()`, `getKing()`, and all `#include "pieces/*.h"`.
   - Update `Board::~Board()` to only `delete[] charBoard;`.
3. In `src/ui/ChessGraphics.cpp` and `src/core/Game.cpp`:
   - Replace `Piece*` selection with `Squares selectedSquare = INVALID;`.
   - Query `board->getPieceColorAt(sq)` / `!board->isSquareEmpty(sq)` and `board->getAllMoves(turn)` for highlights and click-to-move.
4. In `CMakeLists.txt`:
   - Remove `"src/pieces/*.cpp"` from `CORE_SOURCES` and `TEST_CORE_SOURCES`.

ANTI-PATTERN GUARDRAILS:
- Do NOT leave any `#include "pieces/..."` in `src/core/` or `src/ui/`.
- Do NOT break SFML rendering or Human vs Human click-to-move.

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 3
Also launch `.\build\Release\ChessEngine.exe` briefly to confirm the SFML window opens without crashing.
```

### Sub-Phase 2.6: Gold Standard Verification & Benchmark Gate [COMPLETED]
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: README.md, AGENTS.md
- Allowed to modify: README.md (to update documented NPS baseline if changed)
- FORBIDDEN: Do NOT modify any C++ source files unless fixing a failing perft test.

STEP-BY-STEP INSTRUCTIONS:
1. Build in Release mode:
   Set-ExecutionPolicy Bypass -Scope Process
   .\build.ps1 -CleanApp
2. Run Catch2 unit tests:
   .\build\Release\ChessEngineTests.exe
3. Run Perft Depth 4 Gold Standard:
   .\build\Release\ChessEngine.exe --perft 4
   Verify exact node counts:
   - Position 1: 197,281
   - Position 2: 4,085,603
   - Position 3: 43,238
   - Position 4: 422,333
   - Position 5: 2,103,487
   - Position 6: 3,894,594
4. Record total time and average NPS in `README.md`.

MANDATORY VERIFICATION GATE:
100% of Catch2 tests and 100% of Perft Depth 4 positions must output PASSED with zero discrepancies.
```

---

## 5. Level 3: Search Engine Optimization (Granular Sub-Phases)

### Sub-Phase 3.1: 16-Byte Transposition Table Contract
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/TranspositionTable.h, src/core/TranspositionTable.cpp, src/core/Move.h, src/core/ChessTypes.h
- Allowed to modify: src/core/TranspositionTable.h, src/core/TranspositionTable.cpp
- Allowed to create: src/tests/unit/TestTT.cpp
- FORBIDDEN: Do NOT modify Board.*, ChessAI.*, Game.*, or UI files.

EXACT CONTEXT:
- `src/core/ChessTypes.h` already defines `enum TranspositionFlag { EXACT, LOWERBOUND, UPPERBOUND };`. Use a distinct enum `TTFlag` (with `TT_` prefixes) in `TranspositionTable.h` so there is no name collision.
- `Move` (`src/core/Move.h`) has `Squares start`, `Squares end`, `char targetPromotion` (`'\0'` if none, or `'Q','R','B','N','q','r','b','n'`).
- Compact 16-byte TT entry using packed move (`uint16_t` encoding: bits 0..5 = `start`, bits 6..11 = `end`, bits 12..14 = promo code where `0 = none, 1 = KNIGHT, 2 = BISHOP, 3 = ROOK, 4 = QUEEN`):
  enum TTFlag : uint8_t { TT_NONE = 0, TT_EXACT = 1, TT_LOWERBOUND = 2, TT_UPPERBOUND = 3 };
  struct alignas(16) TTEntry {
      uint64_t key = 0;
      int16_t score = 0;
      int16_t eval = 0;
      uint16_t move = 0;
      uint8_t depth = 0;
      uint8_t flag = TT_NONE;
  };
  static_assert(sizeof(TTEntry) == 16, "TTEntry must be exactly 16 bytes");
- Mate score normalization constants in `TranspositionTable.h`:
  constexpr int MATE_SCORE = 30000;
  constexpr int MATE_THRESHOLD = 29000;

STEP-BY-STEP INSTRUCTIONS:
1. In `src/core/TranspositionTable.h` and `src/core/TranspositionTable.cpp`:
   - Replace `TranspositionEntry` and the old `put`/`get` methods with `TTFlag`, `TTEntry`, and helper functions:
     - `inline uint16_t packMove(const Move& m)` (encodes `start`, `end`, and promotion code `0..4`).
     - `inline void unpackMove(uint16_t packed, Squares& start, Squares& end, char& promoChar, Colors sideToMove)` (or `unpackPromoChar` returning uppercase for `WHITE`, lowercase for `BLACK`, `'\0'` for `0`).
   - Give `TranspositionTable` a default-capable constructor: `explicit TranspositionTable(size_t numEntries = (1 << 20));` and `void resize(size_t numEntries);` and `void clear();`.
   - Enforce power-of-2 `tableSize` (round down to nearest power of 2, minimum 1) so indexing is always `key & (tableSize - 1)`.
   - Implement `void store(uint64_t key, int depth, int score, int eval, TTFlag flag, uint16_t move, int ply)`:
     - Mate normalization before storing: if `score > MATE_THRESHOLD`, store `score + ply`; if `score < -MATE_THRESHOLD`, store `score - ply`.
     - Clamp or cast stored score/eval to `int16_t`.
   - Implement `bool probe(uint64_t key, int depth, int alpha, int beta, int& outScore, uint16_t& outMove, int ply) const`:
     - If `entry.key != key`, return `false`.
     - Always set `outMove = entry.move;` on key match (even if `entry.depth < depth`, so move ordering can still use the TT move).
     - Only return `true` (cutoff) if `entry.depth >= depth` AND:
       - `entry.flag == TT_EXACT`, OR
       - `entry.flag == TT_LOWERBOUND && normalizedScore >= beta`, OR
       - `entry.flag == TT_UPPERBOUND && normalizedScore <= alpha`.
     - Mate denormalization on read: if `score > MATE_THRESHOLD`, `score -= ply`; if `score < -MATE_THRESHOLD`, `score += ply`.
2. Create `src/tests/unit/TestTT.cpp` (`#include <catch2/catch_test_macros.hpp>`):
   - Verify `sizeof(TTEntry) == 16`.
   - Verify `packMove` / `unpackMove` round-trip for normal moves and promotions.
   - Verify `store` / `probe` round-trip for `TT_EXACT`, `TT_LOWERBOUND`, `TT_UPPERBOUND`, and shallow-depth miss still setting `outMove`.
   - Verify mate-score normalization: store `MATE_SCORE - 5` at `ply = 5` and probe at `ply = 3` returns `MATE_SCORE - 3`.

ANTI-PATTERN GUARDRAILS:
- Do NOT use `key % tableSize`; use `key & (tableSize - 1)`.
- Do NOT leave unused `TranspositionEntry` references that fail to compile.
- Do NOT introduce any `/W4` compiler warnings (cast explicitly where narrowing to `int16_t` or `uint8_t`).

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
All Catch2 assertions in `TestTT` and all existing unit tests must PASS with 0 warnings.
```

### Sub-Phase 3.2: Incremental Zobrist Hashing in `Board`
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/Zobrist.h, src/core/Board.h, src/core/Board.cpp, src/core/MoveList.h, src/core/ChessTypes.h
- Allowed to modify: src/core/Zobrist.h, src/core/Board.h, src/core/Board.cpp
- Allowed to create: src/tests/unit/TestZobrist.cpp
- FORBIDDEN: Do NOT modify ChessAI.*, Game.*, or UI files.

EXACT CONTEXT:
- `src/core/Zobrist.h` currently has NO `#pragma once` include guard and declares `static` arrays inside `namespace Zobrist`:
  `pieceKeys[2][6][64]`, `sideToMoveKey`, `castlingKeys[16]`, `enPassantKeys[8]`, `initialized`.
  Keep these exact symbol names! Convert `static` to C++17 `inline` variables and add `#pragma once` so all translation units share the same initialized keys.
- `Board` (`src/core/Board.h`) has an unused `uint64_t zobristKey;` member at line 293 AND `StateInfo currentState;` (which has `uint64_t zobristKey;`). Use `currentState.zobristKey` as the single source of truth and remove the unused `Board::zobristKey` member.

STEP-BY-STEP INSTRUCTIONS:
1. In `src/core/Zobrist.h`:
   - Add `#pragma once` at the top.
   - Change `static` variables to `inline` variables (`inline uint64_t pieceKeys[2][6][64]{};`, `inline uint64_t sideToMoveKey = 0ULL;`, `inline uint64_t castlingKeys[16]{};`, `inline uint64_t enPassantKeys[8]{};`, `inline bool initialized = false;`).
   - Add `inline void init()`: if `initialized` is true, return; set `initialized = true;` and fill all keys using a deterministic SplitMix64 PRNG with a fixed seed (e.g. `0x123456789ABCDEF0ULL`).
2. In `src/core/Board.h`:
   - Remove the unused `uint64_t zobristKey;` member.
   - Declare public methods:
     - `uint64_t computeZobristKey() const;`
     - `inline uint64_t getZobristKey() const { return currentState.zobristKey; }`
3. In `src/core/Board.cpp`:
   - `#include "core/Zobrist.h"` and call `Zobrist::init();` inside `Board::initializeBoard()`.
   - Implement `Board::computeZobristKey() const`:
     - XOR `Zobrist::pieceKeys[color][pt][sq]` for every occupied square `sq` (`0..63`).
     - If `fen.activeColor == BLACK`, XOR `Zobrist::sideToMoveKey`.
     - XOR `Zobrist::castlingKeys[currentState.castlingRights & 0xF]`.
     - If `currentState.epSquare != INVALID`, XOR `Zobrist::enPassantKeys[currentState.epSquare % 8]`.
   - At the end of `Board::initializeBoard()`, set `currentState.zobristKey = computeZobristKey();`.
   - In `Board::makeMove(Move move)`, incrementally update `currentState.zobristKey`:
     - Save `uint8_t oldCastling = currentState.castlingRights;` before updating castling rights.
     - If `oldEp != INVALID`, XOR `Zobrist::enPassantKeys[oldEp % 8]`.
     - If `move.targetPromotion != '\0'`: XOR `pieceKeys[us][PAWN][move.start]` and `pieceKeys[us][promoType][move.end]`.
       Else: XOR `pieceKeys[us][pt][move.start]` and `pieceKeys[us][pt][move.end]`.
     - If `captured != NUM_PIECES`, XOR `pieceKeys[them][captured][move.end]`.
     - If en passant (`pt == PAWN && move.end == oldEp`), XOR `pieceKeys[them][PAWN][epCapSq]`.
     - If castling (`pt == KING && std::abs((int)move.start - (int)move.end) == 2`), XOR `pieceKeys[us][ROOK][rookStart]` and `pieceKeys[us][ROOK][rookEnd]`.
     - After setting `currentState.epSquare`, if `currentState.epSquare != INVALID`, XOR `Zobrist::enPassantKeys[currentState.epSquare % 8]`.
     - After updating `currentState.castlingRights`, XOR `Zobrist::castlingKeys[oldCastling]` and `Zobrist::castlingKeys[currentState.castlingRights]`.
     - XOR `Zobrist::sideToMoveKey`.
   - In `Board::undoMove()`, `currentState = prevState;` automatically restores `prevState.zobristKey` (no extra XORs needed).
4. Create `src/tests/unit/TestZobrist.cpp` (`#include <catch2/catch_test_macros.hpp>`):
   - Verify `makeMove` followed by `undoMove` restores the exact `getZobristKey()` AND `board.getZobristKey() == board.computeZobristKey()` after every move (test normal move, capture, castling, en passant, and promotion using moves found via `board.getAllMoves(...)`).
   - Transposition test with identical `epSquare`: compare `1. Nf3 Nf6 2. Nc3 Nc6` vs `1. Nc3 Nc6 2. Nf3 Nf6` (both end with `epSquare == INVALID`) and `REQUIRE` identical `getZobristKey()`. (Do NOT use `1. e4 e5 2. Nf3` vs `1. Nf3 e5 2. e4` because `2. e4` sets `epSquare = E3` while `2. Nf3` has `epSquare = INVALID`.)

ANTI-PATTERN GUARDRAILS:
- Do NOT call `computeZobristKey()` inside `makeMove()`; update `currentState.zobristKey` incrementally with XORs.
- Do NOT leave `Zobrist.h` without `#pragma once` or with `static` mutable arrays.

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 3
All Catch2 assertions in `TestZobrist` and all perft depth 3 tests must PASS with 0 warnings.
```

### Sub-Phase 3.3: Quiescence Search, Negamax Core & MVV-LVA in `ChessAI`
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/ChessAI.h, src/core/ChessAI.cpp, src/core/Board.h, src/core/EvaluationTypes.h, src/core/MoveList.h, src/core/TranspositionTable.h
- Allowed to modify: src/core/ChessAI.h, src/core/ChessAI.cpp, src/core/Board.h (only to add `inline Colors getSideToMove() const` and `inline Bitboard getPieceBB(PieceTypes pt) const`)
- Allowed to create: src/tests/unit/TestSearch.cpp
- FORBIDDEN: Do NOT modify Game.*, UI files, or Board::makeMove/undoMove/generateLegalMoves.

EXACT CONTEXT:
- Currently `ChessAI::evaluateBoard(Board* board)` returns a score from WHITE's perspective (`+` = White ahead, `-` = Black ahead), and `ChessAI::miniMax` uses two-sided minimax with `board->clone()`.
- `Board::makeMove()` does NOT update `gameStatus` (for perft speed), so `board->getGameStatus()` is always `IN_PROGRESS` during search! Terminal states (checkmate/stalemate) MUST be detected when `MoveList` is empty: `board->isInCheck(us) ? (-MATE_SCORE + ply) : 0`.
- Use `MoveList moves; board->generateLegalMoves(moves, us);` instead of `board->getAllMoves(us)` inside recursive search to avoid `std::vector` heap allocations.
- For en passant captures (`m.isEnPassant == true`), `board->getPieceTypeAt(m.end)` is `NUM_PIECES` (empty square), so treat the victim as `PAWN` when computing MVV-LVA!

STEP-BY-STEP INSTRUCTIONS:
1. In `src/core/Board.h`:
   - Add two const inline getters under public:
     `inline Colors getSideToMove() const { return fen.activeColor; }`
     `inline Bitboard getPieceBB(PieceTypes pt) const { return pieceBB[pt]; }`
2. In `src/core/ChessAI.h` and `src/core/ChessAI.cpp`:
   - Remove unused `class Piece;`, `#include "pieces/Piece.h"`, and `getPsqtModifier(Board*, Piece*)`.
   - Add `int evaluateSideToMove(Board* board)` returning `(board->getSideToMove() == WHITE) ? evaluateBoard(board) : -evaluateBoard(board);`.
   - Implement `int quiescenceSearch(Board* board, int alpha, int beta, int ply)` using Negamax (side-to-move perspective):
     - Increment `nodesSearched`.
     - If `ply >= 64`, return `evaluateSideToMove(board);`.
     - Check `bool inCheck = board->isInCheck(board->getSideToMove());`.
     - Generate all legal moves into `MoveList moves; board->generateLegalMoves(moves, board->getSideToMove());`.
     - If `moves.empty()`, return `inCheck ? (-MATE_SCORE + ply) : 0;`.
     - If `!inCheck`:
       - Compute `int standPat = evaluateSideToMove(board);`.
       - If `standPat >= beta`, return `beta;`.
       - If `standPat > alpha`, `alpha = standPat;`.
     - Collect moves to search: if `inCheck`, search ALL legal evasions; otherwise filter to captures/promotions (`!board->isSquareEmpty(m.end) || m.isEnPassant || m.targetPromotion != '\0'`).
     - Score captures with MVV-LVA (`victimScore * 10 - attackerScore`, using `PAWN_SCORE` when `m.isEnPassant`) and sort descending.
     - If `!inCheck` and `standPat + QUEEN_SCORE + 200 < alpha && m.targetPromotion == '\0'` (Delta Pruning), skip that capture.
     - Recurse via `board->makeMove(m); int score = -quiescenceSearch(board, -beta, -alpha, ply + 1); board->undoMove();`.
     - Update `alpha` and return `beta` on `score >= beta`.
   - Convert recursive search to single-board `makeMove`/`undoMove` Negamax (removing `board->clone()` and `evaluateRootMove`) calling `quiescenceSearch(board, alpha, beta, ply)` at `depth <= 0`, while keeping `ChessAI::getBestMove(Board* boardIn, Colors color)` and `setDepth(int)` working for `Game.cpp`.
3. Create `src/tests/unit/TestSearch.cpp` (`#include <catch2/catch_test_macros.hpp>`):
   - Verify `ChessAI` finds mate-in-1 (`"r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4"`, expects `H5 -> F7`).
   - Verify `ChessAI` captures an undefended queen (`"4k3/8/8/3q4/8/8/3R4/4K3 w - - 0 1"`, expects `D2 -> D5`).

ANTI-PATTERN GUARDRAILS:
- Do NOT index `PieceScores[NUM_PIECES]` on en passant captures.
- Do NOT rely on `board->getGameStatus()` inside `quiescenceSearch` or `negamax`.
- Do NOT leave `boardIn` mutated after `getBestMove` returns.

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 3
All Catch2 assertions in `TestSearch` and all perft depth 3 tests must PASS with 0 warnings.
```

### Sub-Phase 3.4: Iterative Deepening, PVS, NMP, LMR & Move Ordering
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/ChessAI.h, src/core/ChessAI.cpp, src/core/TranspositionTable.h, src/core/Board.h, src/core/Board.cpp, src/core/Zobrist.h
- Allowed to modify: src/core/ChessAI.h, src/core/ChessAI.cpp, src/core/Board.h, src/core/Board.cpp (only to add `makeNullMove()` and `undoNullMove()`), src/tests/unit/TestSearch.cpp
- FORBIDDEN: Do NOT modify Game.*, UI files, or Board::makeMove/undoMove/generateLegalMoves.

EXACT CONTEXT:
- `Board` needs `void makeNullMove();` and `void undoNullMove();` for Null Move Pruning:
  - `makeNullMove()`: push `currentState` onto `stateHistory`, set `currentState.epSquare = INVALID`, XOR out `Zobrist::enPassantKeys[oldEp % 8]` if `oldEp != INVALID`, toggle `fen.activeColor`, XOR `Zobrist::sideToMoveKey`.
  - `undoNullMove()`: pop `prevState` from `stateHistory`, restore `currentState = prevState`, toggle `fen.activeColor`.
- Use bounded `ply < 64` checks before indexing `killerMoves[ply][2]`.

STEP-BY-STEP INSTRUCTIONS:
1. In `src/core/Board.h` and `src/core/Board.cpp`:
   - Implement `makeNullMove()` and `undoNullMove()` as described above.
2. In `src/core/ChessAI.h` and `src/core/ChessAI.cpp`:
   - Add members: `TranspositionTable tt;`, `uint16_t killerMoves[64][2]{};`, `int historyTable[2][64][64]{};`.
   - Implement `int negamaxPVS(Board* board, int depth, int alpha, int beta, int ply, bool allowNull)`:
     - If `depth <= 0`, return `quiescenceSearch(board, alpha, beta, ply);`.
     - Increment `nodesSearched`.
     - Save `int origAlpha = alpha;`.
     - Probe `tt.probe(board->getZobristKey(), depth, alpha, beta, ttScore, ttMove, ply)`: if true and `ply > 0`, return `ttScore`.
     - Generate legal moves: `MoveList moves; board->generateLegalMoves(moves, us);`.
     - If `moves.empty()`, return `inCheck ? (-MATE_SCORE + ply) : 0;`.
     - Null Move Pruning (NMP): if `allowNull && ply > 0 && depth >= 3 && !inCheck` and `(board->getOccupied(us) & ~(board->getPieceBB(PAWN) | board->getPieceBB(KING))) != 0ULL`:
       - `board->makeNullMove();`
       - `int R = 2 + depth / 4;`
       - `int nullScore = -negamaxPVS(board, depth - 1 - R, -beta, -beta + 1, ply + 1, false);`
       - `board->undoNullMove();`
       - If `nullScore >= beta`, return `beta;`.
     - Score and sort moves:
       1. `packMove(m) == ttMove` -> `1,000,000`
       2. Captures (MVV-LVA) -> `100,000 + mvvLva`
       3. Killer 0 / Killer 1 (when `ply < 64` and quiet) -> `90,000` / `80,000`
       4. History heuristic `historyTable[us][m.start][m.end]` (capped below `70,000`)
     - PVS + LMR loop over sorted `moves`:
       - `board->makeMove(m);`
       - For `moveIndex == 0`: `score = -negamaxPVS(board, depth - 1, -beta, -alpha, ply + 1, true);`
       - For `moveIndex > 0`:
         - Determine `isQuiet = (board->isSquareEmpty(...) ...)` BEFORE `makeMove` (save `bool isQuiet` before calling `makeMove`).
         - Apply LMR if `depth >= 3 && moveIndex >= 3 && !inCheck && isQuiet`: `reduction = 1 + (moveIndex > 6 ? 1 : 0)`. Search at `depth - 1 - reduction` with `[-alpha - 1, -alpha]`.
         - If zero-window LMR search beats `alpha` (or no LMR), search full-depth zero-window `[-alpha - 1, -alpha]`.
         - If `score > alpha && score < beta`, re-search full window `[-beta, -alpha]`.
       - `board->undoMove();`
       - Update `bestScore`, `bestMove`, `alpha`. On beta cutoff (`score >= beta`): if `isQuiet`, update `killerMoves[ply][1] = killerMoves[ply][0]; killerMoves[ply][0] = packMove(m);` and `historyTable[us][m.start][m.end] += depth * depth;`; break.
     - Store in `tt.store(board->getZobristKey(), depth, bestScore, 0, flag, packMove(bestMove), ply)` where `flag` is `TT_UPPERBOUND` if `bestScore <= origAlpha`, `TT_LOWERBOUND` if `bestScore >= beta`, else `TT_EXACT`.
   - Update `ChessAI::getBestMove(Board* boardIn, Colors color)` to run Iterative Deepening (`for (int d = 1; d <= std::max(1, DEPTH); ++d)`), clearing `killerMoves` and `historyTable` at the start of `getBestMove`.
3. Add a mate-in-2 test to `src/tests/unit/TestSearch.cpp` (`setDepth(4)`).

ANTI-PATTERN GUARDRAILS:
- Do NOT use `std::numeric_limits<int>::min()` / `INT_MIN` for `alpha` (negating `INT_MIN` is undefined behavior in C++); use `-MATE_SCORE - 1000` and `+MATE_SCORE + 1000` (e.g. `-31000` and `+31000`).
- Do NOT check `board->isSquareEmpty(m.end)` for `isQuiet` AFTER `board->makeMove(m)` (the piece has already moved onto `m.end`!).

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 4
All Catch2 assertions and all 6 perft depth 4 positions must PASS with 0 warnings.
```

---

## 6. Level 4: Tapered Evaluation Engine (Granular Sub-Phases)

### Sub-Phase 4.1: `Score` Struct, Phase Formula & PeSTO PSQTs
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/EvaluationTypes.h, src/core/PieceSquareTables.inc, src/core/ChessTypes.h, src/core/Bitboard.h, src/core/Board.h
- Allowed to create: src/core/Evaluation.h, src/core/Evaluation.cpp
- FORBIDDEN: Do NOT modify Board.*, ChessAI.*, Game.*, or UI files. (`Board::getSideToMove()` and `Board::getPieceBB()` were already added in Sub-Phase 3.3.)

EXACT CONTEXT:
- CMakeLists.txt automatically globs `src/core/*.cpp` into both `ChessEngine` and `ChessEngineTests`.
- C++17 `Score` struct:
  struct Score {
      int mg = 0;
      int eg = 0;
      Score operator+(const Score& o) const { return {mg + o.mg, eg + o.eg}; }
      Score operator-(const Score& o) const { return {mg - o.mg, eg - o.eg}; }
      Score operator*(int f) const { return {mg * f, eg * f}; }
  };
- Base material values: Pawn(100,130), Knight(320,325), Bishop(330,340), Rook(500,515), Queen(900,930), King(0,0).
- Phase weights: Knight=1, Bishop=1, Rook=2, Queen=4, `TotalPhase = 24`.
- BERF square indexing: `A8=0..H8=7`, `A1=56..H1=63`. `PSQT[pt][sq]` is written from White's perspective (Rank 8 at indices `0..7`, Rank 1 at indices `56..63`); for Black pieces on `sq`, index `PSQT[pt][sq ^ 56]`.
- Do NOT include `PieceSquareTables.inc` in `Evaluation.cpp` (`PieceSquareTables.inc` holds single `int` tables; `Evaluation.cpp` defines its own `Score PSQT[6][64]` tapered `{mg, eg}` tables).

STEP-BY-STEP INSTRUCTIONS:
1. Create `src/core/Evaluation.h` and `src/core/Evaluation.cpp`:
   - Define `Score`, `PSQT[6][64]` (6 piece types x 64 squares), and `inline int interpolate(Score s, int phase)`:
     `phase = std::clamp(phase, 0, 24);`
     `return (s.mg * phase + s.eg * (24 - phase)) / 24;`
     (Note: `phase == 24` is full middlegame, `phase == 0` is pure endgame.)
2. Implement `int Evaluation::evaluate(const Board& board)`:
   - Iterate `pt` from `PAWN` to `KING`:
     - Extract `Bitboard whiteBB = board.getPieceBB(pt) & board.getOccupied(WHITE);`
     - Extract `Bitboard blackBB = board.getPieceBB(pt) & board.getOccupied(BLACK);`
     - Pop bits with `BitboardUtils::popLSB(bb)`, accumulating `total += Material[pt] + PSQT[pt][sq]` for White, and `total -= (Material[pt] + PSQT[pt][sq ^ 56])` for Black, plus `phase` weights.
   - Interpolate `int eval = interpolate(total, phase);`.
   - Return `(board.getSideToMove() == WHITE) ? eval : -eval;` (side-to-move perspective for Negamax).

ANTI-PATTERN GUARDRAILS:
- Do NOT invert the phase formula (`s.mg * (24 - phase)` is WRONG).
- Do NOT call non-const `board.getFen()` on `const Board& board`; use `board.getSideToMove()`.

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
Build and all existing tests must PASS with 0 warnings.
```

### Sub-Phase 4.2: Pawn Structure, Bishop Pair, Passed Pawns & Rook Open-File Terms + Unit Tests
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/Evaluation.h, src/core/Evaluation.cpp, src/core/Bitboard.h, src/core/Board.h
- Allowed to modify: src/core/Evaluation.cpp
- Allowed to create: src/tests/unit/TestEval.cpp
- FORBIDDEN: Do NOT modify Board.*, Game.*, or UI files.

EXACT CONTEXT:
- BERF bitboard file masks (`A8=0..H8=7`, `A1=56..H1=63`):
  - `constexpr Bitboard FILE_A = 0x0101010101010101ULL;`
  - `FILE_MASKS[f] = FILE_A << f` for `f = 0..7` (A..H).
  - Rank of square `sq` (0=Rank 8, 7=Rank 1): `int rank = sq / 8; int file = sq % 8;`.
  - White advancement rank `0..7` (from Rank 1=0 to Rank 8=7): `int advRank = 7 - (sq / 8);`.
  - Black advancement rank `0..7` (from Rank 8=0 to Rank 1=7): `int advRank = sq / 8;`.

STEP-BY-STEP INSTRUCTIONS:
1. Add positional terms to `Evaluation::evaluate(const Board& board)` (computing White bonus minus Black bonus):
   - **Bishop pair:** `Score{30, 50}` when `BitboardUtils::countSetBits(bishops) >= 2`.
   - **Doubled pawns:** `Score{-15, -25}` per extra pawn when `countSetBits(friendlyPawns & FILE_MASKS[file]) > 1` (or per pawn sharing a file with a friendly pawn).
   - **Isolated pawns:** `Score{-20, -20}` when adjacent files `(file > 0 ? FILE_MASKS[file - 1] : 0ULL) | (file < 7 ? FILE_MASKS[file + 1] : 0ULL)` have no friendly pawns.
   - **Passed pawns:** For each friendly pawn, check if enemy pawns exist on the same or adjacent files ahead of it; if none, add `PassedPawnBonus[advRank]` (e.g. `{0, 0}, {5, 10}, {10, 20}, {20, 40}, {35, 70}, {60, 120}, {100, 200}, {0, 0}` so a 7th-rank passed pawn adds significant endgame value).
   - **Rook open/semi-open files:** For each rook on `file`:
     - If `((whitePawns | blackPawns) & FILE_MASKS[file]) == 0`: add `Score{25, 10}` (open file).
     - Else if `(friendlyPawns & FILE_MASKS[file]) == 0`: add `Score{15, 10}` (semi-open file).
2. Create `src/tests/unit/TestEval.cpp` (`#include <catch2/catch_test_macros.hpp>`):
   - Starting position (`Chess::startingFen`): `std::abs(Evaluation::evaluate(board)) <= 25`.
   - Passed pawn on 7th rank (`"8/4P3/8/8/8/8/k7/7K w - - 0 1"`): `Evaluation::evaluate(board) > 300` (material 130 + 7th-rank PSQT + passed pawn bonus) AND strictly greater than the same pawn on 2nd rank (`"8/8/8/8/8/8/k3P3/7K w - - 0 1"`).
   - Bishop pair (`"4k3/8/8/8/8/8/2BB4/4K3 w - - 0 1"`) evaluates strictly higher than Bishop + Knight (`"4k3/8/8/8/8/8/2BN4/4K3 w - - 0 1"`).

ANTI-PATTERN GUARDRAILS:
- Do NOT shift `FILE_A` off the board (`file - 1` when `file == 0`, or `file + 1` when `file == 7`).

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
All Catch2 assertions in `TestEval` and all existing unit tests must PASS with 0 warnings.
```

### Sub-Phase 4.3: Wire `Evaluation::evaluate` into `ChessAI`
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/ChessAI.h, src/core/ChessAI.cpp, src/core/Evaluation.h
- Allowed to modify: src/core/ChessAI.h, src/core/ChessAI.cpp
- FORBIDDEN: Do NOT modify Board.*, Game.*, or UI files.

EXACT CONTEXT:
- `Evaluation::evaluate(const Board& board)` returns a score from the **side-to-move's perspective** (`+` = side to move is ahead).
- `ChessAI::negamaxPVS` and `ChessAI::quiescenceSearch` (from Level 3) also use side-to-move perspective (Negamax).
- `ChessAI::getBestMove(Board* boardIn, Colors color)` logs `evaluateBoard(boardIn)` at the start of the search.

STEP-BY-STEP INSTRUCTIONS:
1. In `src/core/ChessAI.cpp`:
   - `#include "core/Evaluation.h"`.
   - Replace `ChessAI::evaluateBoard(Board* board)` (or `evaluateSideToMove(Board* board)`) to return `Evaluation::evaluate(*board);` directly.
   - Remove unused legacy evaluation helpers (`calculateMaterialScore`, `isEndgame`, `calculateMobilityScore`, `calculateProtectionScore`, `calculateCheckScore`, `calculateEndgameScore`) and their declarations in `ChessAI.h`.
2. Build and run all unit tests and perft depth 4.

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 4
All Catch2 assertions and all 6 perft depth 4 positions must PASS with 0 warnings.
```

---

## 7. Level 5: Lazy SMP, UCI Protocol & CI (Granular Sub-Phases)

### Sub-Phase 5.1: `SearchPool` Lazy SMP Multithreading
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/ChessAI.h, src/core/ChessAI.cpp, src/core/TranspositionTable.h, src/core/Board.h
- Allowed to modify: src/core/ChessAI.h, src/core/ChessAI.cpp
- Allowed to create: src/core/SearchPool.h, src/core/SearchPool.cpp
- FORBIDDEN: Do NOT modify Game.*, UI files, or src/main.cpp yet.

EXACT CONTEXT:
- `ChessAI` currently owns its own `TranspositionTable tt` and has no external `stopFlag` or `sharedTT` pointer. To support Lazy SMP without breaking `Game.cpp` (which calls `ChessAI::getBestMove(board, color)`), add an optional search entry point on `ChessAI` (e.g. `Move searchPosition(Board& board, int maxDepth, TranspositionTable* externalTT, std::atomic<bool>* stopFlag, int threadId, bool printInfo)`).
- Each worker thread MUST construct its own local `Board localBoard(rootBoard.getFenString());` so threads never mutate a shared `Board`.
- `sharedTT` must be sized BEFORE spawning worker threads and never resized while workers are running.

STEP-BY-STEP INSTRUCTIONS:
1. In `src/core/ChessAI.h` and `src/core/ChessAI.cpp`:
   - Add support for an optional `TranspositionTable* activeTT` (defaulting to `&this->tt` when `externalTT == nullptr`) and `std::atomic<bool>* stopFlag` (checked periodically, e.g. every 2048 nodes in `negamaxPVS`, aborting search cleanly if `*stopFlag == true`).
   - Expose `Move searchPosition(Board& board, int maxDepth, TranspositionTable* externalTT, std::atomic<bool>* stopFlag, int threadId, bool printInfo)` (and keep `getBestMove(Board*, Colors)` working for `Game.cpp`).
2. Create `src/core/SearchPool.h` and `src/core/SearchPool.cpp`:
   - Manage `std::vector<std::thread> workers`, `std::atomic<bool> stopFlag{false}`, and `TranspositionTable sharedTT` (default 64 MB or configurable via `setHashMB(size_t mb)`).
   - Implement `Move startSearch(const Board& rootBoard, int maxDepth, int moveTimeMs, int numThreads)`:
     - Join any prior workers first; set `stopFlag = false`.
     - If `moveTimeMs > 0`, launch a lightweight timer or let Thread 0 monitor elapsed `std::chrono::steady_clock` time and set `stopFlag = true` when `elapsed >= moveTimeMs`.
     - Spawn `numThreads` threads (at least 1): each creates a local `Board` from `rootBoard.getFenString()` and a local `ChessAI` calling `searchPosition(...)` with `&sharedTT` and `&stopFlag`.
     - Thread 0 prints UCI `info depth <d> score cp <s_or_mate> nodes <n> pv <uci_move>` lines (flushed with `std::endl`) when `printInfo` is true and records the final `bestMove`.
     - When Thread 0 finishes (or time expires), set `stopFlag = true`, join all helper threads `1..N-1`, and return Thread 0's `bestMove`.
   - Implement `void stop()` (sets `stopFlag = true` and joins all workers) and `void clearTT()` (`sharedTT.clear()`).

ANTI-PATTERN GUARDRAILS:
- Do NOT pass a non-const `Board&` shared across threads; every thread MUST own its own `Board` instance.
- Do NOT forget to join all `workers` in `~SearchPool()` and before starting a new search.

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
All Catch2 assertions must PASS with 0 warnings.
```

### Sub-Phase 5.2: UCI Protocol Handler & `src/main.cpp --uci`
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/main.cpp, src/core/SearchPool.h, src/core/Board.h, src/core/Move.h, src/core/Logger.h
- Allowed to create: src/core/UCI.h, src/core/UCI.cpp
- Allowed to modify: src/main.cpp
- FORBIDDEN: Do NOT modify Game.*, UI files, or Perft logic.

EXACT CONTEXT:
- `Board` constructor calls `printBoardToConsole()` via `Logger`, which writes ASCII boards to `stdout`. In UCI mode, `stdout` MUST contain ONLY valid UCI protocol lines! Call `Logger::disable();` at the very start of `UCI::loop()`.
- BERF square conversion for UCI move strings (`"e2e4"`, `"e7e8q"`):
  - Parse: `int file = str[0] - 'a'; int rank = '8' - str[1]; Squares start = (Squares)(rank * 8 + file);` (same for `end` from `str[2..3]`; optional `char promo = (str.size() >= 5) ? str[4] : '\0';`).
  - Match against `board.getAllMoves(board.getSideToMove())` where `m.start == start && m.end == end` and `(promo == '\0' || std::tolower(static_cast<unsigned char>(m.targetPromotion)) == promo)`, then call `board.makeMove(m)`.
  - Format `Move` to UCI: `char('a' + (m.start % 8))`, `char('8' - (m.start / 8))`, `char('a' + (m.end % 8))`, `char('8' - (m.end / 8))`, plus `std::tolower(m.targetPromotion)` if `m.targetPromotion != '\0'`.

STEP-BY-STEP INSTRUCTIONS:
1. Create `src/core/UCI.h` and `src/core/UCI.cpp` implementing `UCI::loop()`:
   - Call `Logger::disable();` immediately.
   - Maintain `Board board(Chess::startingFen);`, `SearchPool pool;`, `int threads = 1;`.
   - Read lines from `std::cin` with `std::getline` and handle:
     - `uci`: print `id name ChessEngine`, `id author Edward Koch`, `option name Threads type spin default 1 min 1 max 64`, `option name Hash type spin default 64 min 1 max 4096`, `uciok` (flush with `std::endl`).
     - `isready`: print `readyok` (flush with `std::endl`).
     - `ucinewgame`: `pool.stop(); pool.clearTT(); board = Board(Chess::startingFen);`.
     - `setoption name Threads value <N>`: update `threads` (clamped `1..64`).
     - `setoption name Hash value <MB>`: call `pool.setHashMB(...)`.
     - `position startpos [moves ...]` and `position fen <6-token-fen> [moves ...]`: reconstruct `board`, then apply each UCI move in `moves ...`.
     - `go [depth D] [movetime MS] [wtime W] [btime B] [winc WI] [binc BI]`: compute `maxDepth` (default 6 if only `movetime`/clock given, or 64 if time-managed) and `moveTimeMs`, run `Move best = pool.startSearch(board, maxDepth, moveTimeMs, threads);`, and print `bestmove <uci_move>` (flush with `std::endl`).
     - `stop`: `pool.stop();`.
     - `quit`: `pool.stop(); break;`.
2. In `src/main.cpp`:
   - `#include "core/UCI.h"`.
   - If `arg1 == "--uci"`, call `UCI::loop(); return 0;` while preserving `--perft`, `--fen`, and `--help`.

ANTI-PATTERN GUARDRAILS:
- Do NOT leave `Logger` enabled in UCI mode (ASCII board dumps corrupt UCI output).
- Do NOT forget `std::endl` (or `std::flush`) after every UCI output line.

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  "uci`nisready`nquit" | .\build\Release\ChessEngine.exe --uci
  "position startpos moves e2e4`ngo depth 4`nquit" | .\build\Release\ChessEngine.exe --uci
Confirm `uciok`, `readyok`, and `bestmove <move>` are printed cleanly with zero ASCII board output.
```

### Sub-Phase 5.3: GitHub Actions CI Workflow
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to create: .github/workflows/ci.yml
- FORBIDDEN: Do NOT modify any C++ source files or CMakeLists.txt.

EXACT CONTEXT:
- On `windows-latest` (MSVC multi-config generator), executables are placed in `build/Release/ChessEngineTests.exe` and `build/Release/ChessEngine.exe`.
- On `ubuntu-latest` (single-config Unix Makefiles / Ninja generator), executables are placed in `build/ChessEngineTests` and `build/ChessEngine` (no `Release/` subdirectory).
- On `ubuntu-latest`, SFML 2.6.1 built via FetchContent requires X11, OpenGL, and udev development headers installed via `apt-get` before configuring CMake.

STEP-BY-STEP INSTRUCTIONS:
1. Create `.github/workflows/ci.yml` triggered on `push` and `pull_request` to `main`:
   - Job 1 (`ubuntu-latest`):
     - Checkout repo.
     - Install SFML build dependencies: `sudo apt-get update && sudo apt-get install -y libx11-dev libxrandr-dev libxcursor-dev libxi-dev libudev-dev libgl1-mesa-dev libfreetype-dev`.
     - Configure: `cmake -B build -S . -DCMAKE_BUILD_TYPE=Release`.
     - Build: `cmake --build build --parallel`.
     - Test: `./build/ChessEngineTests` and `./build/ChessEngine --perft 4`.
   - Job 2 (`windows-latest`):
     - Checkout repo.
     - Configure: `cmake -B build -S . -DCMAKE_BUILD_TYPE=Release`.
     - Build: `cmake --build build --config Release --parallel`.
     - Test: `.\build\Release\ChessEngineTests.exe` and `.\build\Release\ChessEngine.exe --perft 4`.

MANDATORY VERIFICATION GATE:
Run local regression in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 4
All unit tests and all 6 perft depth 4 positions must PASS.
```