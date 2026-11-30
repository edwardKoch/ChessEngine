//-------------------------------------------------------
//
// File: Board.cpp
// Author: Edward Koch
// Description: Holds the definitions of the Board Class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    03/03/23    Initial Creation of Board class
//-------------------------------------------------------
#include <iostream>
#include <vector>

#include "Board.h"
#include "core/ChessTypes.h"
#include "core/Logger.h"

// @purpose: Construct and initalize all pieces on the board
// @parameters: string fen that holds a fen position of a board
// @return: None
Board::Board(const char *fenString)
    : charBoard(new char[Chess::NumRanks * Chess::NumFiles]),
      fen(fenString),
      gameStatus(IN_PROGRESS),
      moveHistory(),
      whiteMoves(),
      blackMoves(),
      whiteProtecting(),
      blackProtecting(),
      whiteCheckPaths(),
      blackCheckPaths(),
      pieceBB{},
      colorBB{},
      currentState{0, INVALID, 0, NUM_PIECES, 0ULL}
{
    initializeBoard();
    setCharBoard();
    printBoardToConsole();
    // Do initial calculations for both colors
    calculateAllMoves(WHITE);
    calculateAllMoves(BLACK);
    // Recalculate White moves because initially, black moves were empty
    calculateAllMoves(WHITE);
    processEndgame();
}

// Default Destructor
Board::~Board()
{
    if (charBoard != nullptr)
    {
        delete[] charBoard;
        charBoard = nullptr;
    }
}

// @purpose: Construct and initalize all pieces on the board
// @parameters: None
// @return: None
void Board::initializeBoard()
{
    Attacks::initAttacks();
    for (int i = 0; i < NUM_PIECES; ++i) {
        pieceBB[i] = 0ULL;
    }
    colorBB[WHITE] = 0ULL;
    colorBB[BLACK] = 0ULL;
    currentState.capturedPiece = NUM_PIECES;
    currentState.zobristKey = 0ULL;

    int index = -1;
    int boardIndex = -1;

    // Loop through the entire fen string
    while (fen.piecePlacement[++index] != '\0')
    {
        // Skip all spaces
        if (fen.piecePlacement[index] == ' ')
        {
            continue;
        }

        // Parse the Piece Placement Data
        if (++boardIndex <= H1)
        {
            PieceTypes pType = NUM_PIECES;
            Colors pColor = WHITE;

            switch (fen.piecePlacement[index])
            {
            case 'r':
                pType = ROOK; pColor = BLACK;
                break;

            case 'R':
                pType = ROOK; pColor = WHITE;
                break;

            case 'n':
                pType = KNIGHT; pColor = BLACK;
                break;

            case 'N':
                pType = KNIGHT; pColor = WHITE;
                break;

            case 'b':
                pType = BISHOP; pColor = BLACK;
                break;

            case 'B':
                pType = BISHOP; pColor = WHITE;
                break;

            case 'q':
                pType = QUEEN; pColor = BLACK;
                break;

            case 'Q':
                pType = QUEEN; pColor = WHITE;
                break;

            case 'k':
                pType = KING; pColor = BLACK;
                break;

            case 'K':
                pType = KING; pColor = WHITE;
                break;

            case 'p':
                pType = PAWN; pColor = BLACK;
                break;

            case 'P':
                pType = PAWN; pColor = WHITE;
                break;

            case '/':
                // Decrement the Board index on a 'newline' character
                boardIndex--;
                break;

            default:
                // Decrement the Board index to ignore the pre-increment from the if check
                boardIndex--;

                // Increment the board index by the number of empty squares
                boardIndex += fen.piecePlacement[index] - 48;
                break;
            }

            if (pType != NUM_PIECES && boardIndex >= 0 && boardIndex <= H1) {
                pieceBB[pType] |= (1ULL << boardIndex);
                colorBB[pColor] |= (1ULL << boardIndex);
            }
        }
    }

    currentState.castlingRights = 0;
    if (fen.kingCastleWhite)  currentState.castlingRights |= (1 << 0);
    if (fen.queenCastleWhite) currentState.castlingRights |= (1 << 1);
    if (fen.kingCastleBlack)  currentState.castlingRights |= (1 << 2);
    if (fen.queenCastleBlack) currentState.castlingRights |= (1 << 3);

    currentState.epSquare = (Squares)fen.enPassantTarget;
    currentState.fiftyMoveRule = fen.halfmoveClock;
}

// @purpose: Returns the type of piece occupying square 'sq', or NUM_PIECES if empty.
//           Checks the combined occupancy first for an early-out, then probes each
//           piece-type bitboard until a match is found.
// @parameters: sq - board square to query (A8=0 .. H1=63)
// @return: PieceTypes - type of piece present, or NUM_PIECES if the square is vacant
PieceTypes Board::getPieceTypeAt(Squares sq) const {
    uint64_t mask = (1ULL << sq);
    if (!(getOccupied() & mask)) return NUM_PIECES;   // Square is empty
    for (int t = 0; t < NUM_PIECES; ++t) {
        if (pieceBB[t] & mask) return (PieceTypes)t;
    }
    return NUM_PIECES;
}

// @purpose: Returns the color of the piece on square 'sq'.
//           Check isSquareEmpty() before calling to avoid undefined results on empty squares.
// @parameters: sq - board square to query
// @return: Colors - WHITE or BLACK
Colors Board::getPieceColorAt(Squares sq) const {
    uint64_t mask = (1ULL << sq);
    if (colorBB[WHITE] & mask) return WHITE;
    if (colorBB[BLACK] & mask) return BLACK;
    return WHITE;   // Default fallback (should not reach here on a valid position)
}

// @purpose: Returns the FEN character for the piece on square 'sq'.
//           Uppercase letters represent white pieces, lowercase represent black pieces.
//           Returns '-' if the square is empty.
// @parameters: sq - board square to query
// @return: char - FEN piece character (e.g. 'K', 'q', 'P') or '-' for empty
char Board::getPieceCharAt(Squares sq) const {
    PieceTypes type = getPieceTypeAt(sq);
    if (type == NUM_PIECES) return '-';   // Empty square
    Colors color = getPieceColorAt(sq);
    char c = '-';
    switch (type) {
        case PAWN:   c = 'p'; break;
        case KNIGHT: c = 'n'; break;
        case BISHOP: c = 'b'; break;
        case ROOK:   c = 'r'; break;
        case QUEEN:  c = 'q'; break;
        case KING:   c = 'k'; break;
        default: break;
    }
    // White pieces use uppercase letters (toupper), black pieces use lowercase
    return static_cast<char>((color == WHITE) ? toupper(c) : c);
}

// @purpose: Returns true if no piece (of either color) occupies square 'sq'.
// @parameters: sq - board square to query
// @return: bool - true when the square is empty
bool Board::isSquareEmpty(Squares sq) const {
    return (getOccupied() & (1ULL << sq)) == 0;
}

// @purpose: Determines whether square 'sq' is attacked by any piece of color 'byColor'.
//           Tests each piece type in order using precomputed or on-the-fly attack maps.
//           Uses the "reverse attack" technique: generate attacks FROM the target square
//           as if the target square held a piece of that type, then AND with enemy pieces
//           of that type to detect if any such attacker exists.
// @parameters: sq      - square to test for attacks
//              byColor - the attacking color (WHITE or BLACK)
// @return: bool - true if 'sq' is attacked by any piece belonging to 'byColor'
bool Board::isSquareAttacked(Squares sq, Colors byColor) const {
    Colors enemyColor   = byColor;
    Colors friendlyColor = (byColor == WHITE) ? BLACK : WHITE;

    // Pawn attacks: check if a pawn of 'byColor' attacks 'sq'
    // by looking at pawn attacks FROM sq as if the square belongs to the friendly color
    if ((Attacks::getPawnAttacks(friendlyColor, sq) & pieceBB[PAWN] & colorBB[enemyColor]) != 0) {
        return true;
    }
    // Knight attacks: reverse attack from sq via knight geometry
    if ((Attacks::getKnightAttacks(sq) & pieceBB[KNIGHT] & colorBB[enemyColor]) != 0) {
        return true;
    }
    // King attacks: adjacent squares reachable by king
    if ((Attacks::getKingAttacks(sq) & pieceBB[KING] & colorBB[enemyColor]) != 0) {
        return true;
    }
    // Diagonal attackers: bishop or queen reaching sq along diagonals
    if ((Attacks::getBishopAttacks(sq, getOccupied()) & (pieceBB[BISHOP] | pieceBB[QUEEN]) & colorBB[enemyColor]) != 0) {
        return true;
    }
    // Orthogonal attackers: rook or queen reaching sq along ranks/files
    if ((Attacks::getRookAttacks(sq, getOccupied()) & (pieceBB[ROOK] | pieceBB[QUEEN]) & colorBB[enemyColor]) != 0) {
        return true;
    }

    return false;
}

// @purpose: Returns true if the king of 'color' is currently in check.
//           Locates the king square via getKingSquare(), then tests
//           whether that square is attacked by the opposing color.
// @parameters: color - WHITE or BLACK
// @return: bool - true if the king of 'color' is in check
bool Board::isInCheck(Colors color) const {
    Squares kingSq = getKingSquare(color);
    if (kingSq == INVALID || kingSq > H1) {
        return false;   // King not found (invalid position)
    }
    return isSquareAttacked(kingSq, (color == WHITE) ? BLACK : WHITE);
}

// @purpose: Returns the square of the king belonging to 'color' by scanning
//           the intersection of pieceBB[KING] and colorBB[color].
//           Returns INVALID if no king is present (should not occur in a valid game).
// @parameters: color - WHITE or BLACK
// @return: Squares - square index of the king, or INVALID
Squares Board::getKingSquare(Colors color) const {
    uint64_t kingBB = pieceBB[KING] & colorBB[color];
    if (!kingBB) {
        return INVALID;
    }
    return (Squares)BitboardUtils::getLSB(kingBB);
}

// @purpose: Synchronizes the currentState castling rights, en passant square,
//           and fifty-move clock from the FEN object.
//           Called after loading or modifying the FEN externally to ensure
//           the bitboard state is consistent with the FEN data.
// @parameters: None
// @return: None
void Board::syncBitboardsFromBoard() {
    currentState.castlingRights = 0;
    if (fen.kingCastleWhite)  currentState.castlingRights |= (1 << 0);  // Bit 0: white king-side
    if (fen.queenCastleWhite) currentState.castlingRights |= (1 << 1);  // Bit 1: white queen-side
    if (fen.kingCastleBlack)  currentState.castlingRights |= (1 << 2);  // Bit 2: black king-side
    if (fen.queenCastleBlack) currentState.castlingRights |= (1 << 3);  // Bit 3: black queen-side
    currentState.epSquare = (Squares)fen.enPassantTarget;
    currentState.fiftyMoveRule = fen.halfmoveClock;
}

// @purpose: Generates all pseudo-legal moves for 'color' using bitboard techniques.
//           Pseudo-legal moves are geometrically correct but may leave the king in check.
//           Fully legal moves are obtained by filtering via generateLegalMoves().
//
//           Move generation order: Pawns → Knights → Bishops → Rooks → Queens → King/Castling.
//           A local lambda 'addMove' builds Move objects from (start, end) square pairs
//           and 'addPromotions' emits all four promotion options (Q/R/B/N) when a pawn
//           reaches the back rank.
//
//           Castling is included as a king move from e1/e8 to g1/c1/g8/c8, subject to:
//             - Appropriate castling rights bit being set in currentState.castlingRights
//             - All squares between king and rook being empty
//             - King not currently in check and not passing through an attacked square
//
// @parameters: moveList - [out] MoveList to append pseudo-legal moves to
//              color    - the side to generate moves for (WHITE or BLACK)
// @return: None
void Board::generatePseudoLegalMoves(MoveList& moveList, Colors color) const {
    Bitboard friendly = colorBB[color];
    Bitboard enemy = colorBB[color ^ 1];
    Bitboard occupied = friendly | enemy;
    Bitboard empty = ~occupied;

    auto addMove = [&](Squares start, Squares end, char promo = '\0', bool isEp = false) {
        Move m;
        m.start = start;
        m.end = end;
        m.pieceMoved = getPieceTypeAt(start);
        m.colorMoved = color;
        m.targetPromotion = promo;
        m.isEnPassant = isEp;
        moveList.add(m);
    };

    auto addPromotions = [&](Squares start, Squares end) {
        if (color == WHITE) {
            addMove(start, end, 'Q');
            addMove(start, end, 'R');
            addMove(start, end, 'B');
            addMove(start, end, 'N');
        } else {
            addMove(start, end, 'q');
            addMove(start, end, 'r');
            addMove(start, end, 'b');
            addMove(start, end, 'n');
        }
    };

    // 1. Pawns
    Bitboard pawns = pieceBB[PAWN] & friendly;
    if (color == WHITE) {
        const Bitboard rank2 = 0x00FF000000000000ULL;
        while (pawns) {
            Squares sq = (Squares)BitboardUtils::popLSB(pawns);
            int to = sq - 8;
            if (to >= 0 && (empty & (1ULL << to))) {
                if (to < 8) {
                    addPromotions(sq, (Squares)to);
                } else {
                    addMove(sq, (Squares)to);
                    if ((1ULL << sq) & rank2) {
                        int to2 = sq - 16;
                        if (empty & (1ULL << to2)) {
                            addMove(sq, (Squares)to2);
                        }
                    }
                }
            }

            Bitboard attacks = Attacks::getPawnAttacks(WHITE, sq) & enemy;
            while (attacks) {
                Squares capSq = (Squares)BitboardUtils::popLSB(attacks);
                if (capSq < 8) {
                    addPromotions(sq, capSq);
                } else {
                    addMove(sq, capSq);
                }
            }

            if (currentState.epSquare != INVALID) {
                Bitboard epBB = Attacks::getPawnAttacks(WHITE, sq) & (1ULL << currentState.epSquare);
                if (epBB) {
                    addMove(sq, currentState.epSquare, '\0', true);
                }
            }
        }
    } else {
        const Bitboard rank7 = 0x000000000000FF00ULL;
        while (pawns) {
            Squares sq = (Squares)BitboardUtils::popLSB(pawns);
            int to = sq + 8;
            if (to <= H1 && (empty & (1ULL << to))) {
                if (to >= 56) {
                    addPromotions(sq, (Squares)to);
                } else {
                    addMove(sq, (Squares)to);
                    if ((1ULL << sq) & rank7) {
                        int to2 = sq + 16;
                        if (empty & (1ULL << to2)) {
                            addMove(sq, (Squares)to2);
                        }
                    }
                }
            }

            Bitboard attacks = Attacks::getPawnAttacks(BLACK, sq) & enemy;
            while (attacks) {
                Squares capSq = (Squares)BitboardUtils::popLSB(attacks);
                if (capSq >= 56) {
                    addPromotions(sq, capSq);
                } else {
                    addMove(sq, capSq);
                }
            }

            if (currentState.epSquare != INVALID) {
                Bitboard epBB = Attacks::getPawnAttacks(BLACK, sq) & (1ULL << currentState.epSquare);
                if (epBB) {
                    addMove(sq, currentState.epSquare, '\0', true);
                }
            }
        }
    }

    // 2. Knights
    Bitboard knights = pieceBB[KNIGHT] & friendly;
    while (knights) {
        Squares sq = (Squares)BitboardUtils::popLSB(knights);
        Bitboard targets = Attacks::getKnightAttacks(sq) & ~friendly;
        while (targets) {
            addMove(sq, (Squares)BitboardUtils::popLSB(targets));
        }
    }

    // 3. Bishops
    Bitboard bishops = pieceBB[BISHOP] & friendly;
    while (bishops) {
        Squares sq = (Squares)BitboardUtils::popLSB(bishops);
        Bitboard targets = Attacks::getBishopAttacks(sq, occupied) & ~friendly;
        while (targets) {
            addMove(sq, (Squares)BitboardUtils::popLSB(targets));
        }
    }

    // 4. Rooks
    Bitboard rooks = pieceBB[ROOK] & friendly;
    while (rooks) {
        Squares sq = (Squares)BitboardUtils::popLSB(rooks);
        Bitboard targets = Attacks::getRookAttacks(sq, occupied) & ~friendly;
        while (targets) {
            addMove(sq, (Squares)BitboardUtils::popLSB(targets));
        }
    }

    // 5. Queens
    Bitboard queens = pieceBB[QUEEN] & friendly;
    while (queens) {
        Squares sq = (Squares)BitboardUtils::popLSB(queens);
        Bitboard targets = Attacks::getQueenAttacks(sq, occupied) & ~friendly;
        while (targets) {
            addMove(sq, (Squares)BitboardUtils::popLSB(targets));
        }
    }

    // 6. King & Castling
    Bitboard kings = pieceBB[KING] & friendly;
    if (kings) {
        Squares sq = (Squares)BitboardUtils::getLSB(kings);
        Bitboard targets = Attacks::getKingAttacks(sq) & ~friendly;
        while (targets) {
            addMove(sq, (Squares)BitboardUtils::popLSB(targets));
        }

        if (color == WHITE && sq == E1) {
            if ((currentState.castlingRights & 1) &&
                (empty & ((1ULL << F1) | (1ULL << G1))) == ((1ULL << F1) | (1ULL << G1)) &&
                !isSquareAttacked(E1, BLACK) &&
                !isSquareAttacked(F1, BLACK) &&
                !isSquareAttacked(G1, BLACK)) {
                addMove(E1, G1);
            }
            if ((currentState.castlingRights & 2) &&
                (empty & ((1ULL << D1) | (1ULL << C1) | (1ULL << B1))) == ((1ULL << D1) | (1ULL << C1) | (1ULL << B1)) &&
                !isSquareAttacked(E1, BLACK) &&
                !isSquareAttacked(D1, BLACK) &&
                !isSquareAttacked(C1, BLACK)) {
                addMove(E1, C1);
            }
        } else if (color == BLACK && sq == E8) {
            if ((currentState.castlingRights & 4) &&
                (empty & ((1ULL << F8) | (1ULL << G8))) == ((1ULL << F8) | (1ULL << G8)) &&
                !isSquareAttacked(E8, WHITE) &&
                !isSquareAttacked(F8, WHITE) &&
                !isSquareAttacked(G8, WHITE)) {
                addMove(E8, G8);
            }
            if ((currentState.castlingRights & 8) &&
                (empty & ((1ULL << D8) | (1ULL << C8) | (1ULL << B8))) == ((1ULL << D8) | (1ULL << C8) | (1ULL << B8)) &&
                !isSquareAttacked(E8, WHITE) &&
                !isSquareAttacked(D8, WHITE) &&
                !isSquareAttacked(C8, WHITE)) {
                addMove(E8, C8);
            }
        }
    }
}

// @purpose: Filters pseudo-legal moves to produce a fully legal move list.
//           For each pseudo-legal move, temporarily applies the move to the bitboards
//           (without touching the FEN or stateHistory), then checks whether the moving
//           side's king is in check in the resulting position. If not in check, the move
//           is considered legal and added to 'moveList'.
//
//           Special cases handled during the trial application:
//             - En passant: removes the captured pawn from its actual square (not 'end')
//             - Promotions: places the promoted piece type instead of the pawn
//             - Castling: additionally moves the rook to its post-castle square
//
//           This function modifies and restores local copies of pieceBB/colorBB; the
//           actual board state is never changed, making this safe to call at any time.
//
// @parameters: moveList - [out] MoveList to append fully legal moves to
//              color    - the side whose moves to validate (WHITE or BLACK)
// @return: None
void Board::generateLegalMoves(MoveList& moveList, Colors color) {
    MoveList pseudoMoves;
    generatePseudoLegalMoves(pseudoMoves, color);

    Colors enemyColor = (color == WHITE) ? BLACK : WHITE;

    for (int i = 0; i < pseudoMoves.size(); ++i) {
        const Move& m = pseudoMoves[i];

        Bitboard tmpPieceBB[NUM_PIECES];
        Bitboard tmpColorBB[2];
        for (int p = 0; p < NUM_PIECES; ++p) {
            tmpPieceBB[p] = pieceBB[p];
        }
        tmpColorBB[WHITE] = colorBB[WHITE];
        tmpColorBB[BLACK] = colorBB[BLACK];

        PieceTypes movedType = getPieceTypeAt(m.start);
        Bitboard fromMask = 1ULL << m.start;
        Bitboard toMask = 1ULL << m.end;

        tmpPieceBB[movedType] ^= fromMask;
        tmpColorBB[color] ^= fromMask;

        if (m.isEnPassant) {
            Squares capSq = (color == WHITE) ? (Squares)(m.end + 8) : (Squares)(m.end - 8);
            Bitboard capMask = 1ULL << capSq;
            tmpPieceBB[PAWN] ^= capMask;
            tmpColorBB[enemyColor] ^= capMask;
        } else if (tmpColorBB[enemyColor] & toMask) {
            PieceTypes capType = getPieceTypeAt(m.end);
            tmpPieceBB[capType] ^= toMask;
            tmpColorBB[enemyColor] ^= toMask;
        }

        if (m.targetPromotion != '\0') {
            PieceTypes promoType = QUEEN;
            switch (m.targetPromotion) {
                case 'Q': case 'q': promoType = QUEEN; break;
                case 'R': case 'r': promoType = ROOK; break;
                case 'B': case 'b': promoType = BISHOP; break;
                case 'N': case 'n': promoType = KNIGHT; break;
                default: break;
            }
            tmpPieceBB[promoType] |= toMask;
        } else {
            tmpPieceBB[movedType] |= toMask;
        }
        tmpColorBB[color] |= toMask;

        if (movedType == KING) {
            if (m.start == E1 && m.end == G1) {
                Bitboard rookMask = (1ULL << H1) | (1ULL << F1);
                tmpPieceBB[ROOK] ^= rookMask;
                tmpColorBB[WHITE] ^= rookMask;
            } else if (m.start == E1 && m.end == C1) {
                Bitboard rookMask = (1ULL << A1) | (1ULL << D1);
                tmpPieceBB[ROOK] ^= rookMask;
                tmpColorBB[WHITE] ^= rookMask;
            } else if (m.start == E8 && m.end == G8) {
                Bitboard rookMask = (1ULL << H8) | (1ULL << F8);
                tmpPieceBB[ROOK] ^= rookMask;
                tmpColorBB[BLACK] ^= rookMask;
            } else if (m.start == E8 && m.end == C8) {
                Bitboard rookMask = (1ULL << A8) | (1ULL << D8);
                tmpPieceBB[ROOK] ^= rookMask;
                tmpColorBB[BLACK] ^= rookMask;
            }
        }

        Bitboard kingBB = tmpPieceBB[KING] & tmpColorBB[color];
        if (!kingBB) {
            continue;
        }
        Squares kingSq = (Squares)BitboardUtils::getLSB(kingBB);
        Bitboard tmpOccupied = tmpColorBB[WHITE] | tmpColorBB[BLACK];

        bool inCheck =
            ((Attacks::getPawnAttacks(color, kingSq) & tmpPieceBB[PAWN] & tmpColorBB[enemyColor]) != 0) ||
            ((Attacks::getKnightAttacks(kingSq) & tmpPieceBB[KNIGHT] & tmpColorBB[enemyColor]) != 0) ||
            ((Attacks::getKingAttacks(kingSq) & tmpPieceBB[KING] & tmpColorBB[enemyColor]) != 0) ||
            ((Attacks::getBishopAttacks(kingSq, tmpOccupied) & (tmpPieceBB[BISHOP] | tmpPieceBB[QUEEN]) & tmpColorBB[enemyColor]) != 0) ||
            ((Attacks::getRookAttacks(kingSq, tmpOccupied) & (tmpPieceBB[ROOK] | tmpPieceBB[QUEEN]) & tmpColorBB[enemyColor]) != 0);

        if (!inCheck) {
            moveList.add(m);
        }
    }
}

// @purpose: prints the current state of the board to the console
// @parameters: None
// @return: None
void Board::printBoardToConsole()
{
    for (int square = A8; square <= H1; ++square)
    {
        if (square % Chess::NumRanks == 0)
        {
            Logger::log("%c |", Chess::Rank[square / Chess::NumRanks]);
        }
        char pc = getPieceCharAt((Squares)square);
        Logger::log(" %c", pc);
        if ((square + 1) % Chess::NumRanks == 0)
        {
            Logger::log("\n");
        }
    }
    Logger::log("   ");
    for (int file = 0; file < Chess::NumFiles; ++file)
    {
        Logger::log(" %c", Chess::File[file]);
    }
    Logger::log("\n");
}

// @purpose: prints the possible moves of all pieces
// @parameters: Colors turn - which color is moving
// @return: None
void Board::printAllMoves(Colors turn)
{
    mvVector* moves = getAllMoves(turn);
    for (Move& m : *moves)
    {
        m.printMove(false);
    }
    Logger::log("\n");
}

// @purpose: Prints the move history of the game
// @parameters: If there should be a newline after every move
// @return: None
void Board::printMoveHistory(bool newline)
{
    Logger::enable();
    for (mvVector::iterator it = moveHistory.begin(); it != moveHistory.end(); ++it)
    {
        it->printMove(false);
        if (it->colorMoved == BLACK && newline)
        {
            Logger::log("\n");
        }
    }
    Logger::log("\n\n");
    Logger::restore();
}

// @purpose: Updates the FEN given the game state
// @parameters: None
// @return: None
void Board::calculateFen()
{
    fen.constructFen(getPiecePlacement());
}

// @purpose: Returns the FEN object of the game state
// @parameters: None
// @return: Fen* FEN representation
Fen *Board::getFen()
{
    return &fen;
}

// @purpose: Returns the status of the game
// @parameters: None
// @return: GameResults status
GameResults Board::getGameStatus()
{
    return gameStatus;
}

// @purpose: Generates the FEN.piecePlacement representation of the Board
// @parameters: None
// @return: const char* FEN representation
const char *Board::getPiecePlacement()
{
    const int MaxFenLength = 71;
    char *piecePlacement = new char[MaxFenLength];

    int emptySquares = 0;
    int fenIndex = 0;

    auto appendEmptySquares = [&](int &count) {
        if (count > 0)
        {
            if (count >= 1 && count <= 8)
            {
                piecePlacement[fenIndex++] = static_cast<char>('0' + count);
            }
            count = 0;
        }
    };

    for (int square = A8; square <= H1; ++square)
    {
        // Place the '/' at the end of each rank
        if (square >= A8 && square % Chess::NumRanks == 0)
        {
            appendEmptySquares(emptySquares);
            piecePlacement[fenIndex++] = '/';
        }

        // Count the number of consecutive empty squares
        char pc = getPieceCharAt((Squares)square);
        if (pc == '-')
        {
            emptySquares++;

            // Handle the final character
            if (square == H1)
            {
                appendEmptySquares(emptySquares);
            }
        }
        // If a piece is found after a number of empty squares
        else if (emptySquares > 0)
        {
            appendEmptySquares(emptySquares);
        }

        // If a piece is found
        if (pc != '-')
        {
            // Place the piece (as a char) into the FEN
            piecePlacement[fenIndex++] = pc;
        }
    }

    // Fill the rest of the string with Null Characters
    while (++fenIndex < MaxFenLength)
    {
        piecePlacement[fenIndex] = '\0';
    }

    return piecePlacement;
}

// @purpose: Gets the Fen Representation of the board state
// @parameters: None
// @return: const char* char representation
const char *Board::getFenString()
{
    fen.kingCastleWhite = (currentState.castlingRights & 1) != 0;
    fen.queenCastleWhite = (currentState.castlingRights & 2) != 0;
    fen.kingCastleBlack = (currentState.castlingRights & 4) != 0;
    fen.queenCastleBlack = (currentState.castlingRights & 8) != 0;
    fen.enPassantTarget = currentState.epSquare;
    fen.halfmoveClock = currentState.fiftyMoveRule;
    fen.constructFen(getPiecePlacement());
    return fen.fen;
}

// @purpose: Gets the 64-length character array that represents the board state
// @parameters: None
// @return: const char* char representation
const char *Board::getCharBoard()
{
    return charBoard;
}

// @purpose: Generates a 64-length character array that represents the board state
// @parameters: None
// @return: const char* char representation
void Board::setCharBoard()
{
    for (int square = A8; square <= H1; ++square)
    {
        charBoard[square] = getPieceCharAt((Squares)square);
    }
}

// @purpose: Tells the board that a king is in check from a piece
// @parameters: Path from checker to king, color of king
// @return: None
void Board::addCheckPath(sqVector checkPath, Colors king)
{
    if (king == WHITE)
    {
        whiteCheckPaths.push_back(checkPath);
    }
    else
    {
        blackCheckPaths.push_back(checkPath);
    }
}

// @purpose: Gets all of the check paths from an enemy to a king
// @parameters: Color of king
// @return: vector of paths from which the king is in check
std::vector<sqVector> *Board::getCheckPaths(Colors king)
{
    if (king == WHITE)
    {
        return &whiteCheckPaths;
    }
    else
    {
        return &blackCheckPaths;
    }
}

// @purpose: Calculates all moves of all pieces of one color
// @parameters: Color of the pieces to calculate moves for
// @return: None
void Board::calculateAllMoves(Colors pieceColor)
{
    mvVector *moves = (pieceColor == WHITE) ? &whiteMoves : &blackMoves;
    sqVector *protects = (pieceColor == WHITE) ? &whiteProtecting : &blackProtecting;

    moves->clear();
    protects->clear();

    MoveList legalList;
    generateLegalMoves(legalList, pieceColor);
    moves->reserve(legalList.size());
    for (int i = 0; i < legalList.size(); ++i)
    {
        moves->push_back(legalList[i]);
    }
}

// @purpose: Get all moves of all pieces of one color
// @parameters: Color of the pieces to calculate moves for
// @return: vector of all moves that the color can move to
mvVector *Board::getAllMoves(Colors pieceColor)
{
    calculateAllMoves(pieceColor);
    if (pieceColor == WHITE)
    {
        return &whiteMoves;
    }
    else
    {
        return &blackMoves;
    }
}

// @purpose: Get the move hisotry for the game
// @parameters: None
// @return: Vector of moves that have been played
mvVector *Board::getMoveHistory()
{
    return &moveHistory;
}

// @purpose: Get all squares that one piece is protecting
// @parameters: Color of the pieces to calculate moves for
// @return: vector of all squares that the color can move to
sqVector *Board::getAllProtected(Colors pieceColor)
{
    if (pieceColor == WHITE)
    {
        return &whiteProtecting;
    }
    else
    {
        return &blackProtecting;
    }
}

// @purpose: Converts a promotion character (e.g. 'Q', 'q', 'R', 'n') to its PieceTypes enum.
//           Case-insensitive: 'Q' and 'q' both map to QUEEN.
//           Falls back to QUEEN for any unrecognized character.
// @parameters: c - FEN promotion character
// @return: PieceTypes - corresponding piece type enum value
static PieceTypes promoCharToType(char c)
{
    switch (tolower(c))
    {
        case 'q': return QUEEN;
        case 'r': return ROOK;
        case 'b': return BISHOP;
        case 'n': return KNIGHT;
        default:  return QUEEN;
    }
}

// @purpose: Returns the castling-rights update mask for a given square.
//           When a piece moves from or captures on a rook or king starting square,
//           the corresponding castling rights must be cleared. This lookup table
//           encodes which castling bits to AND into the rights for each of the 64 squares:
//             - A8 (black queen-side rook): clears BQ bit  → mask = 7  (0b0111)
//             - E8 (black king):            clears BK+BQ   → mask = 3  (0b0011)
//             - H8 (black king-side rook):  clears BK bit  → mask = 11 (0b1011)
//             - A1 (white queen-side rook): clears WQ bit  → mask = 13 (0b1101)
//             - E1 (white king):            clears WK+WQ   → mask = 12 (0b1100)
//             - H1 (white king-side rook):  clears WK bit  → mask = 14 (0b1110)
//             - All other squares:          no change      → mask = 15 (0b1111)
// @parameters: sq - board square that was the source or target of the move
// @return: uint8_t - 4-bit mask to AND with currentState.castlingRights
static uint8_t getCastlingMask(Squares sq)
{
    static const uint8_t castlingMask[64] = {
        7,  15, 15, 15, 3,  15, 15, 11, // A8..H8: A8&=~8(7), E8&=~12(3), H8&=~4(11)
        15, 15, 15, 15, 15, 15, 15, 15,
        15, 15, 15, 15, 15, 15, 15, 15,
        15, 15, 15, 15, 15, 15, 15, 15,
        15, 15, 15, 15, 15, 15, 15, 15,
        15, 15, 15, 15, 15, 15, 15, 15,
        15, 15, 15, 15, 15, 15, 15, 15,
        13, 15, 15, 15, 12, 15, 15, 14  // A1..H1: A1&=~2(13), E1&=~3(12), H1&=~1(14)
    };
    return castlingMask[sq];
}

// @purpose: Executes a move on the board, updating all bitboards, state info,
//           active color, and character board representation.
//
//           Processing order:
//             1. Push currentState onto stateHistory and push move onto moveHistory.
//             2. Remove the moving piece from its source square via XOR.
//             3. If a capture: remove the captured piece from the target square.
//             4. If en passant: additionally remove the captured pawn from its actual square.
//             5. If double pawn push: set the new en passant target square.
//             6. If promotion: replace the pawn bitboard bit with the promoted piece.
//             7. If castling: additionally move the rook from its start to its landing square.
//             8. Update castling rights using getCastlingMask for both source and target squares.
//             9. Update the fifty-move rule clock (reset on pawn moves and captures).
//            10. Toggle the active color in the FEN and refresh charBoard.
//
// @parameters: move - fully populated Move object describing the move to execute
// @return: None
void Board::makeMove(Move move)
{
    stateHistory.push_back(currentState);
    moveHistory.push_back(move);

    Colors us = fen.activeColor;
    Colors them = (us == WHITE) ? BLACK : WHITE;

    PieceTypes pt = getPieceTypeAt(move.start);
    PieceTypes captured = getPieceTypeAt(move.end);

    currentState.capturedPiece = captured;
    Squares oldEp = currentState.epSquare;
    currentState.epSquare = INVALID;

    Bitboard fromTo = (1ULL << move.start) | (1ULL << move.end);
    pieceBB[pt] ^= fromTo;
    colorBB[us] ^= fromTo;

    if (captured != NUM_PIECES)
    {
        Bitboard capMask = (1ULL << move.end);
        pieceBB[captured] ^= capMask;
        colorBB[them] ^= capMask;
    }

    // Handle En Passant
    if (pt == PAWN && move.end == oldEp)
    {
        Squares epCapSq = (Squares)(us == WHITE ? move.end + 8 : move.end - 8);
        Bitboard epMask = (1ULL << epCapSq);
        pieceBB[PAWN] ^= epMask;
        colorBB[them] ^= epMask;
    }

    // Handle Double Pawn Push
    if (pt == PAWN && std::abs((int)move.start - (int)move.end) == 16)
    {
        currentState.epSquare = (Squares)(((int)move.start + (int)move.end) / 2);
    }

    // Handle Promotion
    if (move.targetPromotion != '\0')
    {
        PieceTypes promoType = promoCharToType(move.targetPromotion);
        Bitboard endMask = (1ULL << move.end);
        pieceBB[PAWN] ^= endMask;
        pieceBB[promoType] ^= endMask;
    }

    // Handle Castling
    if (pt == KING && std::abs((int)move.start - (int)move.end) == 2)
    {
        Bitboard rookFromTo = 0ULL;
        if (move.end == G1)      rookFromTo = (1ULL << H1) | (1ULL << F1);
        else if (move.end == C1) rookFromTo = (1ULL << A1) | (1ULL << D1);
        else if (move.end == G8) rookFromTo = (1ULL << H8) | (1ULL << F8);
        else if (move.end == C8) rookFromTo = (1ULL << A8) | (1ULL << D8);
        pieceBB[ROOK] ^= rookFromTo;
        colorBB[us] ^= rookFromTo;
    }

    currentState.castlingRights &= getCastlingMask(move.start) & getCastlingMask(move.end);
    currentState.fiftyMoveRule = (pt == PAWN || captured != NUM_PIECES) ? 0 : currentState.fiftyMoveRule + 1;

    fen.activeColor = them;
    setCharBoard();
}

// @purpose: Reverses the last move made on the board, restoring the board to the
//           exact state it was in before makeMove() was called.
//
//           Undoing is performed as the strict inverse of makeMove():
//             1. Pop the most recent Move from moveHistory and StateInfo from stateHistory.
//             2. Toggle the active color back to the moving side.
//             3. If the move was a promotion: convert the promoted piece back to a pawn.
//             4. Move the piece back from the destination to the source square.
//             5. If a capture occurred: restore the captured piece on the destination square.
//             6. If en passant: restore the captured pawn on its actual square
//                (which is one rank behind the en passant target square).
//             7. If castling: move the rook back to its pre-castle starting square.
//             8. Restore currentState from the saved StateInfo (castling rights, ep, clock).
//             9. Refresh charBoard.
//
//           No-op if no moves are recorded in the history.
//
// @parameters: None
// @return: None
void Board::undoMove()
{
    if (moveHistory.empty() || stateHistory.empty())
    {
        return;
    }

    Move move = moveHistory.back();
    moveHistory.pop_back();

    Colors them = fen.activeColor;
    Colors us = (them == WHITE) ? BLACK : WHITE;
    fen.activeColor = us;

    StateInfo prevState = stateHistory.back();
    stateHistory.pop_back();

    // Reverse Promotion
    if (move.targetPromotion != '\0')
    {
        PieceTypes promoType = promoCharToType(move.targetPromotion);
        Bitboard endMask = (1ULL << move.end);
        pieceBB[promoType] ^= endMask;
        pieceBB[PAWN] ^= endMask;
    }

    PieceTypes pt = getPieceTypeAt(move.end);

    // Reverse Castling
    if (pt == KING && std::abs((int)move.start - (int)move.end) == 2)
    {
        Bitboard rookFromTo = 0ULL;
        if (move.end == G1)      rookFromTo = (1ULL << H1) | (1ULL << F1);
        else if (move.end == C1) rookFromTo = (1ULL << A1) | (1ULL << D1);
        else if (move.end == G8) rookFromTo = (1ULL << H8) | (1ULL << F8);
        else if (move.end == C8) rookFromTo = (1ULL << A8) | (1ULL << D8);
        pieceBB[ROOK] ^= rookFromTo;
        colorBB[us] ^= rookFromTo;
    }

    // Reverse piece movement
    Bitboard fromTo = (1ULL << move.start) | (1ULL << move.end);
    pieceBB[pt] ^= fromTo;
    colorBB[us] ^= fromTo;

    // Reverse capture
    if (currentState.capturedPiece != NUM_PIECES)
    {
        Bitboard capMask = (1ULL << move.end);
        pieceBB[currentState.capturedPiece] ^= capMask;
        colorBB[them] ^= capMask;
    }

    // Reverse En Passant
    if (pt == PAWN && move.end == prevState.epSquare)
    {
        Squares epCapSq = (Squares)(us == WHITE ? move.end + 8 : move.end - 8);
        Bitboard epMask = (1ULL << epCapSq);
        pieceBB[PAWN] ^= epMask;
        colorBB[them] ^= epMask;
    }

    currentState = prevState;
    setCharBoard();
}

// @purpose: Checks the current board position for all terminal game conditions.
//           Evaluated in priority order:
//             1. No legal moves + king in check → Checkmate (opponent wins)
//             2. No legal moves + king NOT in check → Stalemate (draw)
//             3. 50-move rule (100 halfmoves without pawn move or capture) → Draw
//             4. 3-fold repetition: same position (placement + active color + castling +
//                en passant) has occurred 3 or more times → Draw
//           Returns IN_PROGRESS if none of the above apply.
// @parameters: None
// @return: GameResults - the ending condition, or IN_PROGRESS
GameResults Board::checkEndgame()
{
    mvVector *moves = getAllMoves(fen.activeColor);

    // Check if there are no legal moves
    if (moves->empty())
    {
        // Check if the current color is in check
        if (isInCheck(fen.activeColor))
        {
            // CheckMate
            if (fen.activeColor == WHITE)
            {
                // Return opposite color win, because we are checking after turn switch
                return BLACK_WIN;
            }
            else
            {
                return WHITE_WIN;
            }
        }

        // If there are no moves, but also no check, then it is a Stalemate
        return DRAW_STALEMATE;
    }

    // Check for Draw by 50 moves (100 halfmoves)
    if (fen.halfmoveClock >= 100)
    {
        return DRAW_50MOVES;
    }

    // Check for 3-fold repetition
    int threeFold = 0;
    mvVector::iterator it = moveHistory.end();
    while (it != moveHistory.begin())
    {
        --it;

        // Captures, Pawn Moves, and Castles reset the repetition rule
        if (it->pieceMoved == PAWN ||
            it->castledFrom != INVALID ||
            it->pieceCaptured != NUM_PIECES)
        {
            break;
        }

        // If the piece placement and castling rights are the same, count a repetition
        if (strcmp(fen.piecePlacement, it->oldFen.piecePlacement) == 0 &&
            fen.activeColor == it->oldFen.activeColor &&
            fen.enPassantTarget == it->oldFen.enPassantTarget &&
            fen.kingCastleWhite == it->oldFen.kingCastleWhite &&
            fen.queenCastleWhite == it->oldFen.queenCastleWhite &&
            fen.kingCastleBlack == it->oldFen.kingCastleBlack &&
            fen.queenCastleBlack == it->oldFen.queenCastleBlack)
        {
            if (++threeFold >= 3)
            {
                return DRAW_REPETITION;
            }
        }
    }

    return IN_PROGRESS;
}

// @purpose: Processes all Endgame functionality
// @parameters: None
// @return: None
void Board::processEndgame()
{
    // Check if there is an endgame condition
    gameStatus = checkEndgame();
    if (gameStatus == IN_PROGRESS)
        return;

    // Logger::log("%s!\n", Chess::EndgameChars[gameStatus]);
}
// @purpose: Clones the current board state into a new heap-allocated Board object.
//           Used by the AI's parallel root-move evaluation: each worker thread
//           receives its own independent Board clone to prevent data races.
//           The clone is constructed from the current FEN string, which captures
//           piece placement, active color, castling rights, en passant, and clocks.
//           The caller is responsible for deleting the returned pointer.
// @parameters: None
// @return: Board* - new Board object representing the current state; caller owns it
Board *Board::clone()
{
    Board *newBoard = new Board(getFenString());
    return newBoard;
}
