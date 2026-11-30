#### Documentation Audit Progress

* [x] src/main.cpp — Functions: printUsage, main; Synced/Updated docstrings: Y; Added inline comments: Z
* [x] src/core/Attacks.h | src/core/Attacks.cpp — Functions: initAttacks, getKnightAttacks, getKingAttacks, getPawnAttacks, getBishopAttacks, getRookAttacks, getQueenAttacks; Synced/Updated docstrings: Y; Added inline comments: Z
* [x] src/core/Bitboard.h | src/core/Bitboard.cpp — Functions: countSetBits, getLSB, popLSB, toString; Synced/Updated docstrings: Y; Added inline comments: Z
* [x] src/core/Board.h | src/core/Board.cpp — Audited 43 functions (1..43 verified); synced/updated 24 docstrings, added 48 inline comments.
* [x] src/core/ChessAI.h | src/core/ChessAI.cpp — Audited 17 functions (1..17 verified); synced/updated 17 docstrings, added 7 inline comments.
* [x] src/core/ChessTypes.h — Audited 0 functions (0 verified); synced/updated 0 docstrings, added 0 inline comments.
* [ ] src/core/EvaluationTypes.h
* [ ] src/core/Fen.h | src/core/Fen.cpp
* [ ] src/core/Game.h | src/core/Game.cpp
* [ ] src/core/Logger.h | src/core/Logger.cpp
* [ ] src/core/Move.h | src/core/Move.cpp
* [ ] src/core/MoveList.h
* [ ] src/core/PieceSquareTables.inc
* [ ] src/core/TranspositionTable.h | src/core/TranspositionTable.cpp
* [ ] src/core/Zobrist.h
* [ ] src/pieces/Bishop.h | src/pieces/Bishop.cpp
* [ ] src/pieces/King.h | src/pieces/King.cpp
* [ ] src/pieces/Knight.h | src/pieces/Knight.cpp
* [ ] src/pieces/Pawn.h | src/pieces/Pawn.cpp
* [ ] src/pieces/Piece.h | src/pieces/Piece.cpp
* [ ] src/pieces/Queen.h | src/pieces/Queen.cpp
* [ ] src/pieces/Rook.h | src/pieces/Rook.cpp
* [ ] src/pieces/SlidingPiece.h | src/pieces/SlidingPiece.cpp
* [ ] src/tests/PerfTest.h | src/tests/PerfTest.cpp
* [ ] src/tests/unit/TestBitboards.cpp
* [ ] src/tests/unit/TestBoardState.cpp
* [ ] src/tests/unit/TestFen.cpp
* [ ] src/tests/unit/TestMoveGen.cpp
* [ ] src/ui/ChessGraphics.h | src/ui/ChessGraphics.cpp

## Flagged Issues

* `src/core/Board.h` / `src/core/Board.cpp`:
  * `Board::Board(const char *fenString)` leaves member `zobristKey` uninitialized in the member initializer list.
  * `Board::getPiecePlacement()` pads the buffer with `while (++fenIndex < MaxFenLength) { piecePlacement[fenIndex] = '\0'; }`, which pre-increments `fenIndex` and skips null-terminating the byte at `piecePlacement[fenIndex]` immediately following the last written character (leaving one uninitialized byte before the null padding).
  * `Board::checkEndgame()` checks `fen.halfmoveClock >= 100` for the 50-move rule and `it->pieceCaptured` / `it->castledFrom` / `it->oldFen` for 3-fold repetition, whereas `Board::makeMove()` only updates `currentState.fiftyMoveRule` (not `fen.halfmoveClock` unless `getFenString()` is called) and `generatePseudoLegalMoves()` does not populate `oldFen`, `castledFrom`, or `pieceCaptured` on generated `Move` structs.
  * `Board.h` declares 5 private methods (`movePiece`, `checkEnPassant`, `checkCastling`, `promotePawn`, `clearAllConditions`) that have no definitions in `Board.cpp`.
* `src/core/ChessAI.h` / `src/core/ChessAI.cpp`:
  * `ChessAI::getBestMove()`: If `allMoves` is empty (e.g. root state has no legal moves) or no root move evaluation exceeds `alpha = INT_MIN` (White) or is less than `beta = INT_MAX` (Black), `bestPath.variation` remains empty, triggering undefined behavior/crash on `bestPath.variation.front()`.
  * `ChessAI::evaluateBoard()`: Does not invoke `calculateMobilityScore()` or `getPsqtModifier()`, leaving both evaluation features unused.
  * `ChessAI::isEndgame()`: Declared and defined, but never invoked anywhere in the codebase.
  * `ChessAI::getBestMove()`: Local variable `pvNode tmpNode;` is declared but never used.
