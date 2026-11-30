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

/**
 * @brief Constructs and initializes a Board object from a FEN string.
 * @param fenString FEN string representing the initial board state.
 * @note Initializes attack tables, piece bitboards, state variables, calculates initial legal moves, and checks for endgame conditions.
 */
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
    // Initialize bitboards, parse FEN string, and setup initial state
    initializeBoard();
    // Refresh visual character array representation
    setCharBoard();
    // Output initial board state
    printBoardToConsole();
    // Compute initial legal moves for White and Black
    calculateAllMoves(WHITE);
    calculateAllMoves(BLACK);
    // Recalculate White moves after Black moves vector is populated
    calculateAllMoves(WHITE);
    // Check if initial position triggers any endgame condition
    processEndgame();
}

/**
 * @brief Destructor for Board, deallocating the charBoard array buffer.
 * @note Frees dynamically allocated memory assigned to charBoard.
 */
Board::~Board()
{
    if (charBoard != nullptr)
    {
        delete[] charBoard;
        charBoard = nullptr;
    }
}

/**
 * @brief Initializes attack tables, bitboards, state info, and parses piece placement from the FEN string.
 * @note Called during construction to populate pieceBB and colorBB from the current FEN piece placement string.
 */
void Board::initializeBoard()
{
    // Ensure attack tables are precomputed
    Attacks::initAttacks();
    // Clear all piece bitboards
    for (int i = 0; i < NUM_PIECES; ++i) {
        pieceBB[i] = 0ULL;
    }
    // Clear color occupancy bitboards
    colorBB[WHITE] = 0ULL;
    colorBB[BLACK] = 0ULL;
    currentState.capturedPiece = NUM_PIECES;
    currentState.zobristKey = 0ULL;

    int index = -1;
    int boardIndex = -1;

    // Loop through the piece placement string portion of the FEN
    while (fen.piecePlacement[++index] != '\0')
    {
        // Skip whitespace delimiters
        if (fen.piecePlacement[index] == ' ')
        {
            continue;
        }

        // Parse piece placement characters onto 0-63 board squares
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
                // Rank separator; compensate for pre-increment
                boardIndex--;
                break;

            default:
                // Digit character indicating empty square count
                boardIndex--;
                // Advance square index by digit value
                boardIndex += fen.piecePlacement[index] - '0';
                break;
            }

            // Set bit in piece and color bitboards for valid parsed piece
            if (pType != NUM_PIECES && boardIndex >= 0 && boardIndex <= H1) {
                pieceBB[pType] |= (1ULL << boardIndex);
                colorBB[pColor] |= (1ULL << boardIndex);
            }
        }
    }

    // Set initial castling rights bits
    currentState.castlingRights = 0;
    if (fen.kingCastleWhite)  currentState.castlingRights |= (1 << 0);
    if (fen.queenCastleWhite) currentState.castlingRights |= (1 << 1);
    if (fen.kingCastleBlack)  currentState.castlingRights |= (1 << 2);
    if (fen.queenCastleBlack) currentState.castlingRights |= (1 << 3);

    currentState.epSquare = (Squares)fen.enPassantTarget;
    currentState.fiftyMoveRule = fen.halfmoveClock;
}

/**
 * @brief Returns the type of piece occupying square 'sq', or NUM_PIECES if empty.
 * @param sq Square index (0 = A8, 63 = H1) to query.
 * @return PieceTypes Type of piece present, or NUM_PIECES if vacant.
 * @note Probes piece bitboards after verifying occupancy mask for speed.
 */
PieceTypes Board::getPieceTypeAt(Squares sq) const {
    uint64_t mask = (1ULL << sq);
    // Return NUM_PIECES early if target square is unoccupied
    if (!(getOccupied() & mask)) return NUM_PIECES;
    // Iterate piece types to find matching bitboard
    for (int t = 0; t < NUM_PIECES; ++t) {
        if (pieceBB[t] & mask) return (PieceTypes)t;
    }
    return NUM_PIECES;
}

/**
 * @brief Returns the color of the piece occupying square 'sq'.
 * @param sq Square index (0 = A8, 63 = H1) to query.
 * @return Colors WHITE or BLACK.
 * @note Precondition: Square must be occupied. Check isSquareEmpty prior to invocation.
 */
Colors Board::getPieceColorAt(Squares sq) const {
    uint64_t mask = (1ULL << sq);
    // Check white color bitboard
    if (colorBB[WHITE] & mask) return WHITE;
    // Check black color bitboard
    if (colorBB[BLACK] & mask) return BLACK;
    return WHITE;   // Default fallback
}

/**
 * @brief Returns the FEN character representation for the piece on square 'sq'.
 * @param sq Square index (0 = A8, 63 = H1) to query.
 * @return char FEN piece character ('P','N','B','R','Q','K' for White; lowercase for Black; '-' if empty).
 * @note Converts piece type and color into standard FEN notation character.
 */
char Board::getPieceCharAt(Squares sq) const {
    PieceTypes type = getPieceTypeAt(sq);
    // Empty square returns dash
    if (type == NUM_PIECES) return '-';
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
    // Uppercase for White, lowercase for Black
    return static_cast<char>((color == WHITE) ? toupper(c) : c);
}

/**
 * @brief Checks whether square 'sq' is vacant of any piece.
 * @param sq Square index (0 = A8, 63 = H1) to query.
 * @return bool True if square is empty, false otherwise.
 * @note Performs bitwise test against combined board occupancy mask.
 */
bool Board::isSquareEmpty(Squares sq) const {
    return (getOccupied() & (1ULL << sq)) == 0;
}

/**
 * @brief Determines whether square 'sq' is attacked by any piece of the specified color.
 * @param sq Target square index to test for attack.
 * @param byColor Color of attacking side (WHITE or BLACK).
 * @return bool True if square is attacked by at least one piece of color byColor.
 * @note Performs reverse attack generation from target square against enemy bitboards.
 */
bool Board::isSquareAttacked(Squares sq, Colors byColor) const {
    Colors enemyColor   = byColor;
    Colors friendlyColor = (byColor == WHITE) ? BLACK : WHITE;

    // Test pawn attack mask from sq against enemy pawns
    if ((Attacks::getPawnAttacks(friendlyColor, sq) & pieceBB[PAWN] & colorBB[enemyColor]) != 0) {
        return true;
    }
    // Test knight attack mask from sq against enemy knights
    if ((Attacks::getKnightAttacks(sq) & pieceBB[KNIGHT] & colorBB[enemyColor]) != 0) {
        return true;
    }
    // Test king attack mask from sq against enemy king
    if ((Attacks::getKingAttacks(sq) & pieceBB[KING] & colorBB[enemyColor]) != 0) {
        return true;
    }
    // Test bishop/queen diagonal attacks from sq against enemy bishops/queens
    if ((Attacks::getBishopAttacks(sq, getOccupied()) & (pieceBB[BISHOP] | pieceBB[QUEEN]) & colorBB[enemyColor]) != 0) {
        return true;
    }
    // Test rook/queen orthogonal attacks from sq against enemy rooks/queens
    if ((Attacks::getRookAttacks(sq, getOccupied()) & (pieceBB[ROOK] | pieceBB[QUEEN]) & colorBB[enemyColor]) != 0) {
        return true;
    }

    return false;
}

/**
 * @brief Checks whether the king of the specified color is currently in check.
 * @param color Color of king to test (WHITE or BLACK).
 * @return bool True if king square is attacked by opposing color, false otherwise.
 * @note Finds king square and invokes isSquareAttacked.
 */
bool Board::isInCheck(Colors color) const {
    Squares kingSq = getKingSquare(color);
    // Return false if king square is invalid (e.g. king missing)
    if (kingSq == INVALID || kingSq > H1) {
        return false;
    }
    // Test if king square is under attack by opponent
    return isSquareAttacked(kingSq, (color == WHITE) ? BLACK : WHITE);
}

/**
 * @brief Locates the square index of the king belonging to the specified color.
 * @param color Color of king (WHITE or BLACK).
 * @return Squares Square index (0-63) of the king, or INVALID if not found.
 * @note Uses LSB extraction on pieceBB[KING] & colorBB[color].
 */
Squares Board::getKingSquare(Colors color) const {
    uint64_t kingBB = pieceBB[KING] & colorBB[color];
    // Return INVALID if no king bit is set
    if (!kingBB) {
        return INVALID;
    }
    // Return 0-indexed LSB position of king bit
    return (Squares)BitboardUtils::getLSB(kingBB);
}

/**
 * @brief Synchronizes castling rights, en passant square, and halfmove clock from FEN to currentState.
 * @note Updates currentState field values directly from internal Fen struct attributes.
 */
void Board::syncBitboardsFromBoard() {
    currentState.castlingRights = 0;
    if (fen.kingCastleWhite)  currentState.castlingRights |= (1 << 0);  // Bit 0: white king-side
    if (fen.queenCastleWhite) currentState.castlingRights |= (1 << 1);  // Bit 1: white queen-side
    if (fen.kingCastleBlack)  currentState.castlingRights |= (1 << 2);  // Bit 2: black king-side
    if (fen.queenCastleBlack) currentState.castlingRights |= (1 << 3);  // Bit 3: black queen-side
    currentState.epSquare = (Squares)fen.enPassantTarget;
    currentState.fiftyMoveRule = fen.halfmoveClock;
}

/**
 * @brief Generates all pseudo-legal moves for the specified color into moveList.
 * @param moveList Output MoveList vector populated with pseudo-legal moves.
 * @param color Side (WHITE or BLACK) whose moves to generate.
 * @note Generates geometrically valid moves including castling and promotions without verifying self-check.
 */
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

/**
 * @brief Generates all strictly legal moves for the specified color into moveList.
 * @param moveList Output MoveList vector populated with legal moves.
 * @param color Side (WHITE or BLACK) whose moves to generate.
 * @note Filters pseudo-legal moves by testing whether execution leaves friendly king in check.
 */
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

/**
 * @brief Prints a visual ASCII representation of the current board position to the console logger.
 * @note Iterates through all 64 squares and outputs rank labels, piece characters, and file labels.
 */
void Board::printBoardToConsole()
{
    // Iterate over 64 board squares
    for (int square = A8; square <= H1; ++square)
    {
        // Log rank number at the start of each rank
        if (square % Chess::NumRanks == 0)
        {
            Logger::log("%c |", Chess::Rank[square / Chess::NumRanks]);
        }
        char pc = getPieceCharAt((Squares)square);
        Logger::log(" %c", pc);
        // Log newline at the end of each rank
        if ((square + 1) % Chess::NumRanks == 0)
        {
            Logger::log("\n");
        }
    }
    // Output bottom file headers
    Logger::log("   ");
    for (int file = 0; file < Chess::NumFiles; ++file)
    {
        Logger::log(" %c", Chess::File[file]);
    }
    Logger::log("\n");
}

/**
 * @brief Prints all legal moves available to the specified color to the console logger.
 * @param turn Active color (WHITE or BLACK) whose moves are printed.
 * @note Calculates all moves for the specified color and outputs each move string.
 */
void Board::printAllMoves(Colors turn)
{
    mvVector* moves = getAllMoves(turn);
    // Iterate and print move representation strings
    for (Move& m : *moves)
    {
        m.printMove(false);
    }
    Logger::log("\n");
}

/**
 * @brief Prints the move history log to the console output.
 * @param newline If true, inserts a newline character after every Black move.
 * @note Temporarily enables logger to output the full history of executed moves.
 */
void Board::printMoveHistory(bool newline)
{
    Logger::enable();
    // Iterate through entire history vector
    for (mvVector::iterator it = moveHistory.begin(); it != moveHistory.end(); ++it)
    {
        it->printMove(false);
        // Add newline formatting after Black turns if requested
        if (it->colorMoved == BLACK && newline)
        {
            Logger::log("\n");
        }
    }
    Logger::log("\n\n");
    Logger::restore();
}

/**
 * @brief Constructs and updates the FEN string from the current bitboard position.
 * @note Converts bitboard piece placement into standard FEN notation stored in the internal Fen object.
 */
void Board::calculateFen()
{
    fen.constructFen(getPiecePlacement());
}

/**
 * @brief Retrieves a pointer to the internal FEN state object.
 * @return Fen* Pointer to the internal FEN object storing game state data.
 * @note Returns mutable pointer to the FEN object for querying active color, castling, and clocks.
 */
Fen *Board::getFen()
{
    return &fen;
}

/**
 * @brief Retrieves the current game status enum value.
 * @return GameResults Returns IN_PROGRESS, WHITE_WIN, BLACK_WIN, DRAW_STALEMATE, DRAW_50MOVES, or DRAW_REPETITION.
 * @note Reflects the game result cached in currentState or evaluated by checkEndgame().
 */
GameResults Board::getGameStatus()
{
    return gameStatus;
}

/**
 * @brief Generates a heap-allocated FEN piece placement string from the bitboard state.
 * @return const char* Pointer to C-string representing FEN piece placement (e.g., "rnbqkbnr/pppppppp/...").
 * @note Caller is responsible for lifetime management if stored outside internal FEN updates.
 */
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

    // Iterate through A8 to H1 to build FEN string
    for (int square = A8; square <= H1; ++square)
    {
        // Insert rank separator '/' between ranks
        if (square >= A8 && square % Chess::NumRanks == 0)
        {
            appendEmptySquares(emptySquares);
            piecePlacement[fenIndex++] = '/';
        }

        char pc = getPieceCharAt((Squares)square);
        if (pc == '-')
        {
            emptySquares++;

            if (square == H1)
            {
                appendEmptySquares(emptySquares);
            }
        }
        else if (emptySquares > 0)
        {
            appendEmptySquares(emptySquares);
        }

        if (pc != '-')
        {
            piecePlacement[fenIndex++] = pc;
        }
    }

    // Pad remaining buffer with null terminators
    while (++fenIndex < MaxFenLength)
    {
        piecePlacement[fenIndex] = '\0';
    }

    return piecePlacement;
}

/**
 * @brief Returns the complete FEN string representing the current board state.
 * @return const char* Pointer to C-string containing complete FEN data.
 * @note Updates internal FEN struct fields (castling, en passant target, clocks) prior to returning string.
 */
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
