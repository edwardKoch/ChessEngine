#### Documentation Audit Progress

* [x] src/main.cpp — Audited 2 docstrings; added 0 inline comments. (41.8s)
* [x] src/core/Attacks.h | src/core/Attacks.cpp — Audited 7 docstrings; added 0 inline comments. (2m 30.6s)
* [x] src/core/Bitboard.h | src/core/Bitboard.cpp — Audited 1 docstrings; added 0 inline comments. (51.1s)
* [x] src/core/Board.h | src/core/Board.cpp — Audited 36 docstrings; added 0 inline comments. (10m 20.5s)
* [x] src/core/ChessAI.h | src/core/ChessAI.cpp — Audited 16 docstrings; added 0 inline comments. (4m 23.6s)
* [x] src/core/ChessTypes.h — Audited 16 docstrings; added 0 inline comments. (44.1s)
* [x] src/core/EvaluationTypes.h — Audited 1 docstrings; added 0 inline comments. (15.3s)
* [x] src/core/Fen.h | src/core/Fen.cpp — Audited 6 docstrings; added 0 inline comments. (1m 37.5s)
* [x] src/core/Game.h | src/core/Game.cpp — Synchronized 9 docstrings; fixed stale comments and added inline comments.
* [x] src/core/Logger.h | src/core/Logger.cpp — Audited 4 docstrings; added 0 inline comments. (25.6s)
* [x] src/core/Move.h | src/core/Move.cpp — Synchronized 5 docstrings (converted remaining // @brief); added inline comments.
* [x] src/core/MoveList.h — Audited 12 docstrings; added 0 inline comments. (33.3s)
* [x] src/core/PieceSquareTables.inc — Audited file header and added section comments for all 6 PSQT arrays without altering values.
* [x] src/core/TranspositionTable.h | src/core/TranspositionTable.cpp — Converted 7 docstrings to synchronized /** ... */ blocks; added inline comments.
* [x] src/core/Zobrist.h — Audited 6 docstrings; added 0 inline comments. (20.7s)
* [x] src/pieces/Bishop.h | src/pieces/Bishop.cpp — Audited 3 docstrings; added 0 inline comments. (27.5s)
* [x] src/pieces/King.h | src/pieces/King.cpp — Converted 3 docstrings to synchronized /** ... */ blocks.
* [x] src/pieces/Knight.h | src/pieces/Knight.cpp — Converted 4 docstrings to synchronized /** ... */ blocks.
* [x] src/pieces/Pawn.h | src/pieces/Pawn.cpp — Converted 5 docstrings to synchronized /** ... */ blocks.
* [x] src/pieces/Piece.h | src/pieces/Piece.cpp — Converted 15 docstrings to synchronized /** ... */ blocks.
* [x] src/pieces/Queen.h | src/pieces/Queen.cpp — Audited 3 docstrings; added 0 inline comments. (29.5s)
* [x] src/pieces/Rook.h | src/pieces/Rook.cpp — Audited 3 docstrings; added 0 inline comments. (28.0s)
* [x] src/pieces/SlidingPiece.h | src/pieces/SlidingPiece.cpp — Converted 5 docstrings to synchronized /** ... */ blocks.
* [x] src/tests/PerfTest.h | src/tests/PerfTest.cpp — Converted 4 docstrings to synchronized /** ... */ blocks; added inline comments.
* [x] src/tests/unit/TestBitboards.cpp — Audited 3 docstrings; added 9 inline comments. (18.0s)
* [x] src/tests/unit/TestBoardState.cpp — Audited 3 docstrings; added 2 inline comments. (12.7s)
* [x] src/tests/unit/TestFen.cpp — Audited 3 docstrings; added 0 inline comments. (21.9s)
* [x] src/tests/unit/TestMoveGen.cpp — Audited 4 docstrings; added 0 inline comments. (24.5s)
* [x] src/ui/ChessGraphics.h | src/ui/ChessGraphics.cpp — Converted 14 docstrings to synchronized /** ... */ blocks; fixed copy-pasted descriptions and added inline comments.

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
* `src/core/PieceSquareTables.inc`:
  * `KING_EG_PSQT` (Black table, first row): Missing trailing comma after `-50` (`-50,-30,-30,-30,-30,-30,-30,-50` followed by `-30,-30,...`), causing `-50 - 30` (`-80`) to be evaluated as a single element, shifting all subsequent entries and leaving the final element zero-initialized.
* `src/core/Game.cpp`:
  * `Game::~Game()` is empty and leaks heap-allocated `board` and `drawer` pointers.
  * `Game::getSettings()` declares an unused local enum `Menus { MODE_SELECT, COLOR_SELECT }` silenced with `(void)` casts.
* `src/ui/ChessGraphics.cpp`:
  * `ChessGraphics::~ChessGraphics()` is empty and leaks heap-allocated `window` and all 64 `sf::Sprite*` elements in `pieceSprites`.
  * `ChessGraphics::drawPvcMenu()` contains a redundant self-assignment `yPos = yPos;`.
* `src/tests/PerfTest.h` / `src/tests/PerfTest.cpp`:
  * `PerfTest::timeT()` is an empty unimplemented stub.
* `src/pieces/` (`Piece`, `King`, `Knight`, `Pawn`, `Bishop`, `Rook`, `Queen`, `SlidingPiece`):
  * `CMakeLists.txt` does not compile `src/pieces/*.cpp`; these legacy OOP piece classes are uncompiled dead code superseded by bitboard move generation in `Board.cpp` and contain stale pre-refactor code (e.g., `Piece.cpp` assigns `this` to `PieceTypes move.pieceMoved` and `King.cpp` assigns `move.pieceCastled`).
