# ChessEngine Architectural Upgrade Plan & AI Execution Roadmap

## 1. Current State Summary & Codebase Audit

**Last Audited:** 2026-11-29  
**Build Status:** `ChessEngine.exe` and `ChessEngineTests.exe` compile cleanly with `/W4` (0 warnings) via `.\build.ps1 -CleanApp` (with `Set-ExecutionPolicy Bypass -Scope Process`).  
**Test & Benchmark Baseline:**
- `ChessEngineTests.exe`: 11 assertions in 3 test cases pass (however, `TestMoveGen.cpp` contains shallow/incomplete assertions).
- `ChessEngine.exe --perft 3`: All 6 positions PASS (277,949 nodes in 7.316s, **37,991 NPS** — still running the legacy polymorphic `Piece* board[64]` move generator).

### Task & Level Reconciliation Matrix

| Phase / Task | Status | Verified Reality in Codebase |
| :--- | :--- | :--- |
| **Level 1.1: CMakeLists, Warnings, Sanitizers, `.clang-format`** | **Partially Completed / Incomplete** | `CMakeLists.txt` has `/W4`, `-Wall -Wextra -Wpedantic`, `ENABLE_SANITIZERS`, Catch2 v3.5.2, and `ChessEngineTests`. Missing: `.clang-format` does not exist; `build.ps1` does not check `$LASTEXITCODE` on CMake/MSBuild failures. |
| **Level 1.2: Memory Leak Cleanup (`Board`, `Fen`)** | **Partially Completed / Incomplete** | `Board::~Board()` frees `board[0..63]` and `charBoard`; `Fen.cpp` has no raw `new`/`delete`. Gaps: `Board.h` declares `getZobristKey()` and `computeZobristKey()` with **no implementation** in `Board.cpp`; `Board::makeMove()` drops captured `Piece*` pointers (`board[move.end] = 0`). |
| **Level 1.3: Unit Testing Suite (`src/tests/unit/`)** | **Partially Completed / Incomplete** | `TestFen.cpp` and `TestBoardState.cpp` test real behavior, but `TestMoveGen.cpp` is shallow (checks initial square characters and `IN_PROGRESS` instead of actually testing en-passant execution, check-blocked castling, or pinned pieces). |
| **Level 2.1: Bitboard Primitives & Build Integration** | **Completed & Verified** | `Bitboard.h/.cpp`, `Attacks.h/.cpp`, `MoveList.h` compile cleanly, use BERF (`A8=0, H1=63`), and define `StateInfo`. Minor: `Attacks::initAttacks()` is re-run on every `Board` construction. |
| **Level 2.2: Board Bitboard State & Attack Queries** | **Partially Completed / Incomplete** | `pieceBB`, `colorBB`, `isSquareAttacked`, `isInCheck`, `getKingSquare`, `getPieceTypeAt`, `getPieceColorAt`, `getPieceCharAt` exist in `Board`. Gaps: `currentState.capturedPiece` and `currentState.zobristKey` are uninitialized in `initializeBoard()`; `makeMove()`/`undoMove()` do **not** update bitboards yet (dual-state desync); zero unit tests cover bitboard queries. |
| **Level 2.3: Bitboard MoveGen & Adapter Bridge** | **Not Started** | `generatePseudoLegalMoves` / `generateLegalMoves` do not exist. `Board::getAllMoves()` still returns legacy `whiteMoves` / `blackMoves`. |
| **Level 2.4: Bitboard `makeMove` / `undoMove`** | **Not Started** | `makeMove()` / `undoMove()` still manipulate `Piece* board[64]` and `Piece::calculateMoves()`. |
| **Level 2.5: Decouple `Move`, `Game`, `ChessGraphics`** | **Not Started** | `Move.h` still holds `Piece*` members; `src/pieces/*` is still compiled. |
| **Level 2.6: Gold Standard Perft 4 & NPS Gate** | **Not Started** | Pending 2.3–2.5. |
| **Level 3: Search Optimization (TT, QSearch, PVS, NMP, LMR)** | **Not Started** | Early `TranspositionTable.h/.cpp` and `Zobrist.h` exist but are unintegrated and do not match the 16-byte `TTEntry` contract. `ChessAI` still uses basic `miniMax` + `std::async`. |
| **Level 4: Tapered Evaluation** | **Not Started** | `EvaluationTypes.h` and `PieceSquareTables.inc` are the original 2023 static tables. |
| **Level 5: Lazy SMP, UCI Protocol & CI** | **Not Started** | No `UCI.*`, `SearchPool.*`, or `.github/workflows/ci.yml` exist. |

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

## 3. Remediation Tasks (Execute BEFORE Level 2.3)

### Task R1: Fix Orphaned Board Declarations, Uninitialized StateInfo & Attack Init Guard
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

### Task R2: Harden `build.ps1` Exit Codes & Add `.clang-format`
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

### Task R3: Fix Shallow `TestMoveGen.cpp` & Add Bitboard Query Unit Tests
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

## 4. Level 2 (Remaining Sub-Phases 2.3 – 2.6): Bitboard MoveGen & Integration

### Sub-Phase 2.3: Bitboard Move Generation & Adapter Bridge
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

### Sub-Phase 2.4: Bitboard `makeMove` / `undoMove` with `StateInfo` Stack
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

### Sub-Phase 2.5: Decouple `Move`, `Game`, `ChessGraphics` & Retire `src/pieces/*`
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

### Sub-Phase 2.6: Gold Standard Verification & Benchmark Gate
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
- Compact 16-byte TT entry using packed move (`uint16_t` encoding: bits 0..5 = start, bits 6..11 = end, bits 12..14 = promo piece type):
  enum TTFlag : uint8_t { TT_NONE = 0, TT_EXACT = 1, TT_LOWERBOUND = 2, TT_UPPERBOUND = 3 };
  struct alignas(16) TTEntry {
      uint64_t key;
      int16_t score;
      int16_t eval;
      uint16_t move;
      uint8_t depth;
      uint8_t flag;
  };
  static_assert(sizeof(TTEntry) == 16, "TTEntry must be exactly 16 bytes");
- Mate score normalization constants: `constexpr int MATE_SCORE = 30000; constexpr int MATE_THRESHOLD = 29000;`

STEP-BY-STEP INSTRUCTIONS:
1. Update `src/core/TranspositionTable.h` and `.cpp` to store `std::vector<TTEntry>` sized to a power of 2 (using `key & (tableSize - 1)` indexing).
2. Implement `store(uint64_t key, int depth, int score, int eval, TTFlag flag, uint16_t move, int ply)` and `probe(uint64_t key, int depth, int alpha, int beta, int& outScore, uint16_t& outMove, int ply)` with mate-score normalization (`+/- ply` around `MATE_THRESHOLD`).
3. Create `src/tests/unit/TestTT.cpp` verifying `sizeof(TTEntry) == 16`, store/probe round-trip, and mate-score ply normalization.

MANDATORY VERIFICATION GATE:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
All assertions must PASS with 0 warnings.
```

### Sub-Phase 3.2: Incremental Zobrist Hashing in `Board`
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/Zobrist.h, src/core/Board.h, src/core/Board.cpp, src/core/MoveList.h
- Allowed to modify: src/core/Zobrist.h, src/core/Board.h, src/core/Board.cpp
- Allowed to create: src/tests/unit/TestZobrist.cpp
- FORBIDDEN: Do NOT modify ChessAI.*, Game.*, or UI files.

STEP-BY-STEP INSTRUCTIONS:
1. Implement deterministic PRNG (e.g., SplitMix64 with fixed seed) in `Zobrist::init()` for:
   - `pieceKeys[2][6][64]`, `sideKey`, `castlingKeys[16]`, `epKeys[8]`.
2. Implement `Board::computeZobristKey() const` and `Board::getZobristKey() const` in `Board.cpp`.
3. Initialize `currentState.zobristKey = computeZobristKey();` in `Board::initializeBoard()`.
4. Incrementally XOR `currentState.zobristKey` in `Board::makeMove()` and restore `prevState.zobristKey` in `Board::undoMove()`.
5. Create `src/tests/unit/TestZobrist.cpp` verifying:
   - `makeMove` followed by `undoMove` restores the exact `zobristKey`.
   - Transposition test: `1. e4 e5 2. Nf3` and `1. Nf3 e5 2. e4` produce identical `zobristKey`.

MANDATORY VERIFICATION GATE:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
All assertions must PASS with 0 warnings.
```

### Sub-Phase 3.3: Quiescence Search & MVV-LVA in `ChessAI`
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/ChessAI.h, src/core/ChessAI.cpp, src/core/Board.h, src/core/EvaluationTypes.h, src/core/MoveList.h
- Allowed to modify: src/core/ChessAI.h, src/core/ChessAI.cpp
- FORBIDDEN: Do NOT modify Board.*, Game.*, or UI files.

STEP-BY-STEP INSTRUCTIONS:
1. Refactor `ChessAI` to use `board->makeMove(m)` and `board->undoMove()` on a single `Board` instead of `board->clone()` inside the recursive search.
2. Implement `int quiescenceSearch(Board* board, int alpha, int beta, int ply)`:
   - If `board->isInCheck(board->getFen()->activeColor)`, do NOT stand-pat; search all legal evasions.
   - Otherwise compute `standPat = evaluateBoard(board);`. If `standPat >= beta` return `beta`; if `standPat > alpha` set `alpha = standPat`.
   - Filter/order captures with MVV-LVA (`victimValue * 10 - attackerValue`) and apply Delta Pruning (`standPat + QUEEN_SCORE + 200 < alpha && move.targetPromotion == '\0'`).
3. Call `quiescenceSearch` at `depth == 0` instead of returning `evaluateBoard(board)` directly.

MANDATORY VERIFICATION GATE:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --fen "r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4" 2
```

### Sub-Phase 3.4: Iterative Deepening, PVS, NMP, LMR & Move Ordering
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/ChessAI.h, src/core/ChessAI.cpp, src/core/TranspositionTable.h, src/core/Board.h
- Allowed to modify: src/core/ChessAI.h, src/core/ChessAI.cpp
- FORBIDDEN: Do NOT modify Board.*, Game.*, or UI files.

STEP-BY-STEP INSTRUCTIONS:
1. Add `TranspositionTable tt`, `Move killerMoves[64][2]`, and `int historyTable[2][64][64]` to `ChessAI`.
2. Implement `int negamaxPVS(Board* board, int depth, int alpha, int beta, int ply, bool allowNull)`:
   - Probe `tt` at start; return on valid cutoff.
   - Null Move Pruning (NMP): if `allowNull && depth >= 3 && !inCheck` and side to move has non-pawn material, make null move (toggle side to move, clear EP), search at `depth - 1 - (2 + depth / 4)`, unmake null move; if `score >= beta` return `beta`.
   - Order moves: TT move -> MVV-LVA captures -> Killer moves -> History heuristic.
   - PVS + LMR: full window for `moveIndex == 0`; for `moveIndex > 0`, apply LMR (`reduction = 1 + (moveIndex > 6 ? 1 : 0)`) on quiet moves when `depth >= 3 && !inCheck`, search zero-window `[-alpha-1, -alpha]`, re-search full window if `score > alpha && score < beta`.
   - Store result in `tt`.
3. Update `ChessAI::getBestMove` to run Iterative Deepening (`depth = 1 .. DEPTH`).

MANDATORY VERIFICATION GATE:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --fen "r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4" 2
  .\build\Release\ChessEngine.exe --perft 4
```

---

## 6. Level 4: Tapered Evaluation Engine (Granular Sub-Phases)

### Sub-Phase 4.1: `Score` Struct, Phase Formula & PeSTO PSQTs
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/EvaluationTypes.h, src/core/PieceSquareTables.inc, src/core/ChessTypes.h
- Allowed to create: src/core/Evaluation.h, src/core/Evaluation.cpp
- FORBIDDEN: Do NOT modify Board.*, ChessAI.*, Game.*, or UI files yet.

EXACT CONTEXT:
- C++17 `Score` struct:
  struct Score {
      int mg = 0;
      int eg = 0;
      Score operator+(const Score& o) const { return {mg + o.mg, eg + o.eg}; }
      Score operator-(const Score& o) const { return {mg - o.mg, eg - o.eg}; }
      Score operator*(int f) const { return {mg * f, eg * f}; }
  };
- Base values: Pawn(100,130), Knight(320,325), Bishop(330,340), Rook(500,515), Queen(900,930), King(0,0).
- Phase weights: Knight=1, Bishop=1, Rook=2, Queen=4, `TotalPhase = 24`.

STEP-BY-STEP INSTRUCTIONS:
1. Create `src/core/Evaluation.h` and `src/core/Evaluation.cpp` defining `Score`, `PSQT[6][64]` (BERF indexing: flip Black square with `sq ^ 56`), and `int interpolate(Score s, int phase)`.
2. Implement `int Evaluation::evaluate(const Board& board)` summing material + PSQTs for White minus Black, computing `phase` (clamped to `[0, 24]`), and returning `(board.getSideToMove() == WHITE) ? eval : -eval`.

MANDATORY VERIFICATION GATE:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
```

### Sub-Phase 4.2: Pawn Structure, Bishop Pair & Rook Open-File Terms + Unit Tests
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/Evaluation.h, src/core/Evaluation.cpp, src/core/Bitboard.h, src/core/Board.h
- Allowed to modify: src/core/Evaluation.cpp
- Allowed to create: src/tests/unit/TestEval.cpp
- FORBIDDEN: Do NOT modify Board.*, Game.*, or UI files.

STEP-BY-STEP INSTRUCTIONS:
1. Add to `Evaluation::evaluate`:
   - Bishop pair bonus `Score{30, 50}` when bishop count >= 2.
   - Doubled pawn penalty `Score{-15, -25}` per pawn sharing a file with a friendly pawn.
   - Isolated pawn penalty `Score{-20, -20}` when adjacent files have no friendly pawns.
   - Rook open-file bonus `Score{25, 10}` (no pawns on file) and semi-open `Score{15, 10}` (no friendly pawns on file).
2. Create `src/tests/unit/TestEval.cpp` verifying:
   - Starting position evaluation is near 0 (`std::abs(eval) <= 25`).
   - Passed pawn on 7th rank (`"8/4P3/8/8/8/8/k7/7K w - - 0 1"`) evaluates > +800 cp.
   - Bishop pair position evaluates higher than Bishop + Knight.

MANDATORY VERIFICATION GATE:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
```

### Sub-Phase 4.3: Wire `Evaluation::evaluate` into `ChessAI`
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/ChessAI.cpp, src/core/Evaluation.h
- Allowed to modify: src/core/ChessAI.cpp
- FORBIDDEN: Do NOT modify Board.*, Game.*, or UI files.

STEP-BY-STEP INSTRUCTIONS:
1. Replace `ChessAI::evaluateBoard(Board* board)` body with `return Evaluation::evaluate(*board);`.
2. Verify build and run tests.

MANDATORY VERIFICATION GATE:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 4
```

---

## 7. Level 5: Lazy SMP, UCI Protocol & CI (Granular Sub-Phases)

### Sub-Phase 5.1: `SearchPool` Lazy SMP Multithreading
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/core/ChessAI.h, src/core/ChessAI.cpp, src/core/TranspositionTable.h, src/core/Board.h
- Allowed to create: src/core/SearchPool.h, src/core/SearchPool.cpp
- FORBIDDEN: Do NOT modify Game.*, UI files, or main.cpp yet.

STEP-BY-STEP INSTRUCTIONS:
1. Create `SearchPool` managing `std::vector<std::thread> workers`, `std::atomic<bool> stopFlag{false}`, and a shared `TranspositionTable* sharedTT`.
2. Implement `startSearch(const Board& rootBoard, int maxDepth, int moveTimeMs, int numThreads)` and `stop()`.
3. Thread 0 monitors `stopFlag` / time limit and prints UCI `info` lines; helper threads `1..N-1` run iterative deepening into `sharedTT`.

MANDATORY VERIFICATION GATE:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
```

### Sub-Phase 5.2: UCI Protocol Handler & `main.cpp --uci`
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to read: src/main.cpp, src/core/SearchPool.h, src/core/Board.h, src/core/Move.h
- Allowed to create: src/core/UCI.h, src/core/UCI.cpp
- Allowed to modify: src/main.cpp
- FORBIDDEN: Do NOT modify Game.*, UI files, or Perft logic.

STEP-BY-STEP INSTRUCTIONS:
1. Implement `UCI::loop()` handling `uci`, `isready`, `ucinewgame`, `setoption name Threads/Hash`, `position [startpos | fen ...] [moves ...]`, `go ...`, `stop`, and `quit` (flush every line with `std::endl`).
2. In `src/main.cpp`, if `argv[1]` is `"--uci"`, call `UCI::loop()` and return 0 while preserving `--perft` and `--fen`.

MANDATORY VERIFICATION GATE:
Run in PowerShell:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  "uci`nisready`nquit" | .\build\Release\ChessEngine.exe --uci
  "position startpos moves e2e4`ngo depth 4`nquit" | .\build\Release\ChessEngine.exe --uci
```

### Sub-Phase 5.3: GitHub Actions CI Workflow
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to create: .github/workflows/ci.yml
- FORBIDDEN: Do NOT modify any C++ source files.

STEP-BY-STEP INSTRUCTIONS:
1. Create `.github/workflows/ci.yml` building on `ubuntu-latest` and `windows-latest` via CMake, running `ChessEngineTests`, and running `ChessEngine --perft 4`.

MANDATORY VERIFICATION GATE:
Validate YAML syntax and run local regression:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 4
```


### Sub-Phase 5.3: GitHub Actions CI Workflow
```text
STRICT SCOPE & FILE BOUNDARIES:
- Allowed to create: .github/workflows/ci.yml
- FORBIDDEN: Do NOT modify any C++ source files.

STEP-BY-STEP INSTRUCTIONS:
1. Create `.github/workflows/ci.yml` building on `ubuntu-latest` and `windows-latest` via CMake, running `ChessEngineTests`, and running `ChessEngine --perft 4`.

MANDATORY VERIFICATION GATE:
Validate YAML syntax and run local regression:
  Set-ExecutionPolicy Bypass -Scope Process
  .\build.ps1 -CleanApp
  .\build\Release\ChessEngineTests.exe
  .\build\Release\ChessEngine.exe --perft 4
```