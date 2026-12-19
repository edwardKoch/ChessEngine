/**
 * @file Board.cpp
 * @author Edward Koch
 * @brief Implements the Board class for bitboard state, move generation, and game rules.
 *
 * Revision History:
 * - E. Koch | 03/03/23 | Initial Creation of Board class
 */
#include <iostream>
#include <vector>

#include "Board.h"
#include "core/ChessTypes.h"
#include "core/Logger.h"
#include "core/Zobrist.h"

/**
 * @brief Constructs and initializes a Board object from a FEN string.
 * @param fen FEN string representing the initial board state.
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
    // Release dynamically allocated 64-byte character board buffer if still owned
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

    // Map FEN castling booleans into the 4-bit castlingRights mask
    currentState.castlingRights = 0;
    if (fen.kingCastleWhite)  currentState.castlingRights |= (1 << 0);
    if (fen.queenCastleWhite) currentState.castlingRights |= (1 << 1);
    if (fen.kingCastleBlack)  currentState.castlingRights |= (1 << 2);
    if (fen.queenCastleBlack) currentState.castlingRights |= (1 << 3);

    // Copy en passant square and halfmove clock from parsed FEN state
    currentState.epSquare = (Squares)fen.enPassantTarget;
    currentState.fiftyMoveRule = fen.halfmoveClock;

    // Initialize Zobrist keys and compute initial hash
    Zobrist::init();
    currentState.zobristKey = computeZobristKey();
}

/**
 * @brief Computes the full 64-bit Zobrist hash key from scratch for the current board position.
 * @return uint64_t 64-bit Zobrist hash.
 */
uint64_t Board::computeZobristKey() const
{
    uint64_t key = 0ULL;
    for (int sq = A8; sq <= H1; ++sq)
    {
        if (!isSquareEmpty((Squares)sq))
        {
            Colors c = getPieceColorAt((Squares)sq);
            PieceTypes pt = getPieceTypeAt((Squares)sq);
            key ^= Zobrist::pieceKeys[c][pt][sq];
        }
    }
    if (fen.activeColor == BLACK)
    {
        key ^= Zobrist::sideToMoveKey;
    }
    key ^= Zobrist::castlingKeys[currentState.castlingRights & 0xF];
    if (currentState.epSquare != INVALID)
    {
        key ^= Zobrist::enPassantKeys[currentState.epSquare % 8];
    }
    return key;
}

/**
 * @brief Returns the type of piece occupying square 'sq', or NUM_PIECES if empty.
 * @param sq Square index (0 = A8, 63 = H1) to query.
 * @return PieceTypes Type of piece present, or NUM_PIECES if vacant.
 * @note Probes piece bitboards after verifying occupancy mask for speed.
 */
PieceTypes Board::getPieceTypeAt(Squares sq) const {
    // Build single-bit mask for the queried square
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
    // Map internal piece enum to lowercase FEN character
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
    // Test whether the square's bit is clear in the combined occupancy bitboard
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
    // Derive defender color so pawn reverse-attack lookup faces the attacking side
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
    // Rebuild 4-bit castling rights mask from parsed FEN booleans
    currentState.castlingRights = 0;
    if (fen.kingCastleWhite)  currentState.castlingRights |= (1 << 0);  // Bit 0: white king-side
    if (fen.queenCastleWhite) currentState.castlingRights |= (1 << 1);  // Bit 1: white queen-side
    if (fen.kingCastleBlack)  currentState.castlingRights |= (1 << 2);  // Bit 2: black king-side
    if (fen.queenCastleBlack) currentState.castlingRights |= (1 << 3);  // Bit 3: black queen-side
    // Synchronize en passant target and fifty-move clock from FEN
    currentState.epSquare = (Squares)fen.enPassantTarget;
    currentState.fiftyMoveRule = fen.halfmoveClock;
}

/**
 * @brief Generates all pseudo-legal moves for the specified color into moveList.
 * @param moveList Output MoveList populated with pseudo-legal moves.
 * @param color Side (WHITE or BLACK) whose moves to generate.
 * @note Generates geometrically valid moves including castling and promotions without verifying self-check.
 */
void Board::generatePseudoLegalMoves(MoveList& moveList, Colors color) const {
    // Partition board occupancy into friendly, enemy, combined occupied, and empty bitboards
    Bitboard friendly = colorBB[color];
    Bitboard enemy = colorBB[color ^ 1];
    Bitboard occupied = friendly | enemy;
    Bitboard empty = ~occupied;

    // Helper to construct and append a Move entry to moveList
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

    // Helper to emit all four promotion options (Q, R, B, N) in the side's case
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
        // Rank 2 bitmask (squares A2..H2, indices 48..55) for double-push eligibility
        const Bitboard rank2 = 0x00FF000000000000ULL;
        while (pawns) {
            Squares sq = (Squares)BitboardUtils::popLSB(pawns);
            // Single push advances White pawns north by one rank (-8)
            int to = sq - 8;
            if (to >= 0 && (empty & (1ULL << to))) {
                if (to < 8) {
                    // Reaching rank 8 (0..7) triggers pawn promotion
                    addPromotions(sq, (Squares)to);
                } else {
                    addMove(sq, (Squares)to);
                    // Allow two-square push from rank 2 when intermediate and target squares are empty
                    if ((1ULL << sq) & rank2) {
                        int to2 = sq - 16;
                        if (empty & (1ULL << to2)) {
                            addMove(sq, (Squares)to2);
                        }
                    }
                }
            }

            // Intersect diagonal pawn attack mask with enemy occupancy for captures
            Bitboard attacks = Attacks::getPawnAttacks(WHITE, sq) & enemy;
            while (attacks) {
                Squares capSq = (Squares)BitboardUtils::popLSB(attacks);
                if (capSq < 8) {
                    addPromotions(sq, capSq);
                } else {
                    addMove(sq, capSq);
                }
            }

            // Generate en passant capture if the active ep square is attacked by this pawn
            if (currentState.epSquare != INVALID) {
                Bitboard epBB = Attacks::getPawnAttacks(WHITE, sq) & (1ULL << currentState.epSquare);
                if (epBB) {
                    addMove(sq, currentState.epSquare, '\0', true);
                }
            }
        }
    } else {
        // Rank 7 bitmask (squares A7..H7, indices 8..15) for double-push eligibility
        const Bitboard rank7 = 0x000000000000FF00ULL;
        while (pawns) {
            Squares sq = (Squares)BitboardUtils::popLSB(pawns);
            // Single push advances Black pawns south by one rank (+8)
            int to = sq + 8;
            if (to <= H1 && (empty & (1ULL << to))) {
                if (to >= 56) {
                    // Reaching rank 1 (56..63) triggers pawn promotion
                    addPromotions(sq, (Squares)to);
                } else {
                    addMove(sq, (Squares)to);
                    // Allow two-square push from rank 7 when intermediate and target squares are empty
                    if ((1ULL << sq) & rank7) {
                        int to2 = sq + 16;
                        if (empty & (1ULL << to2)) {
                            addMove(sq, (Squares)to2);
                        }
                    }
                }
            }

            // Intersect diagonal pawn attack mask with enemy occupancy for captures
            Bitboard attacks = Attacks::getPawnAttacks(BLACK, sq) & enemy;
            while (attacks) {
                Squares capSq = (Squares)BitboardUtils::popLSB(attacks);
                if (capSq >= 56) {
                    addPromotions(sq, capSq);
                } else {
                    addMove(sq, capSq);
                }
            }

            // Generate en passant capture if the active ep square is attacked by this pawn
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
        // Exclude squares occupied by friendly pieces from precomputed knight attacks
        Bitboard targets = Attacks::getKnightAttacks(sq) & ~friendly;
        while (targets) {
            addMove(sq, (Squares)BitboardUtils::popLSB(targets));
        }
    }

    // 3. Bishops
    Bitboard bishops = pieceBB[BISHOP] & friendly;
    while (bishops) {
        Squares sq = (Squares)BitboardUtils::popLSB(bishops);
        // Compute diagonal sliding rays blocked by occupied squares, excluding friendly blockers
        Bitboard targets = Attacks::getBishopAttacks(sq, occupied) & ~friendly;
        while (targets) {
            addMove(sq, (Squares)BitboardUtils::popLSB(targets));
        }
    }

    // 4. Rooks
    Bitboard rooks = pieceBB[ROOK] & friendly;
    while (rooks) {
        Squares sq = (Squares)BitboardUtils::popLSB(rooks);
        // Compute orthogonal sliding rays blocked by occupied squares, excluding friendly blockers
        Bitboard targets = Attacks::getRookAttacks(sq, occupied) & ~friendly;
        while (targets) {
            addMove(sq, (Squares)BitboardUtils::popLSB(targets));
        }
    }

    // 5. Queens
    Bitboard queens = pieceBB[QUEEN] & friendly;
    while (queens) {
        Squares sq = (Squares)BitboardUtils::popLSB(queens);
        // Combine diagonal and orthogonal sliding rays, excluding friendly blockers
        Bitboard targets = Attacks::getQueenAttacks(sq, occupied) & ~friendly;
        while (targets) {
            addMove(sq, (Squares)BitboardUtils::popLSB(targets));
        }
    }

    // 6. King & Castling
    Bitboard kings = pieceBB[KING] & friendly;
    if (kings) {
        Squares sq = (Squares)BitboardUtils::getLSB(kings);
        // Generate single-step king moves to squares not occupied by friendly pieces
        Bitboard targets = Attacks::getKingAttacks(sq) & ~friendly;
        while (targets) {
            addMove(sq, (Squares)BitboardUtils::popLSB(targets));
        }

        // Check White castling rights, empty intermediate squares, and non-attacked transit path
        if (color == WHITE && sq == E1) {
            // White kingside (bit 0): F1, G1 empty and E1, F1, G1 safe
            if ((currentState.castlingRights & 1) &&
                (empty & ((1ULL << F1) | (1ULL << G1))) == ((1ULL << F1) | (1ULL << G1)) &&
                !isSquareAttacked(E1, BLACK) &&
                !isSquareAttacked(F1, BLACK) &&
                !isSquareAttacked(G1, BLACK)) {
                addMove(E1, G1);
            }
            // White queenside (bit 1): D1, C1, B1 empty and E1, D1, C1 safe
            if ((currentState.castlingRights & 2) &&
                (empty & ((1ULL << D1) | (1ULL << C1) | (1ULL << B1))) == ((1ULL << D1) | (1ULL << C1) | (1ULL << B1)) &&
                !isSquareAttacked(E1, BLACK) &&
                !isSquareAttacked(D1, BLACK) &&
                !isSquareAttacked(C1, BLACK)) {
                addMove(E1, C1);
            }
        } else if (color == BLACK && sq == E8) {
            // Black kingside (bit 2): F8, G8 empty and E8, F8, G8 safe
            if ((currentState.castlingRights & 4) &&
                (empty & ((1ULL << F8) | (1ULL << G8))) == ((1ULL << F8) | (1ULL << G8)) &&
                !isSquareAttacked(E8, WHITE) &&
                !isSquareAttacked(F8, WHITE) &&
                !isSquareAttacked(G8, WHITE)) {
                addMove(E8, G8);
            }
            // Black queenside (bit 3): D8, C8, B8 empty and E8, D8, C8 safe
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
 * @param moveList Output MoveList populated with strictly legal moves.
 * @param color Side (WHITE or BLACK) whose moves to generate.
 * @note Filters pseudo-legal moves by testing whether execution leaves friendly king in check.
 */
void Board::generateLegalMoves(MoveList& moveList, Colors color) {
    // Generate candidate pseudo-legal moves before filtering out self-checks
    MoveList pseudoMoves;
    generatePseudoLegalMoves(pseudoMoves, color);

    Colors enemyColor = (color == WHITE) ? BLACK : WHITE;

    for (int i = 0; i < pseudoMoves.size(); ++i) {
        const Move& m = pseudoMoves[i];

        // Copy bitboards locally so move legality can be tested without mutating Board state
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

        // Clear the moving piece from its origin square
        tmpPieceBB[movedType] ^= fromMask;
        tmpColorBB[color] ^= fromMask;

        // Remove captured piece (en passant pawn sits one rank behind destination)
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

        // Place promoted piece or original piece onto the destination square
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

        // Relocate the rook when simulating a castling move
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

        // Locate friendly king on simulated bitboards and test all enemy attack rays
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

        // Keep move only if friendly king is not left in check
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
 * @note Returns the cached gameStatus member, updated by processEndgame().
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

    // Helper to flush consecutive empty squares as a single FEN digit ('1'-'8')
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
            // Accumulate empty squares until a piece or board end is reached
            emptySquares++;

            if (square == H1)
            {
                appendEmptySquares(emptySquares);
            }
        }
        else if (emptySquares > 0)
        {
            // Flush accumulated empty-square count before writing the piece character
            appendEmptySquares(emptySquares);
        }

        // Write non-empty piece character to the FEN placement buffer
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
    // Sync currentState castling flags, ep target, and halfmove clock into internal Fen before formatting
    fen.kingCastleWhite = (currentState.castlingRights & 1) != 0;
    fen.queenCastleWhite = (currentState.castlingRights & 2) != 0;
    fen.kingCastleBlack = (currentState.castlingRights & 4) != 0;
    fen.queenCastleBlack = (currentState.castlingRights & 8) != 0;
    fen.enPassantTarget = currentState.epSquare;
    fen.halfmoveClock = currentState.fiftyMoveRule;
    fen.constructFen(getPiecePlacement());
    return fen.fen;
}

/**
 * @brief Returns a pointer to the 64-character array representing board square contents.
 * @return const char* Array of 64 characters (A8=0 to H1=63) representing pieces or empty squares.
 * @note Character array is updated by setCharBoard() after move execution.
 */
const char *Board::getCharBoard()
{
    return charBoard;
}

/**
 * @brief Populates the internal charBoard array by querying piece characters for all 64 squares.
 * @note Synchronizes 64-element character array with current bitboard piece layout.
 */
void Board::setCharBoard()
{
    // Populate each square of charBoard with its FEN piece character or '-'
    for (int square = A8; square <= H1; ++square)
    {
        charBoard[square] = getPieceCharAt((Squares)square);
    }
}

/**
 * @brief Adds a ray path of square indices responsible for putting the specified king in check.
 * @param checkPath Vector of square indices from checking piece to king.
 * @param king Color of the king currently under check (WHITE or BLACK).
 * @note Appends path vector to whiteCheckPaths or blackCheckPaths.
 */
void Board::addCheckPath(sqVector checkPath, Colors king)
{
    // Append the checking ray path to the corresponding king's check-path list
    if (king == WHITE)
    {
        whiteCheckPaths.push_back(checkPath);
    }
    else
    {
        blackCheckPaths.push_back(checkPath);
    }
}

/**
 * @brief Returns a pointer to the vector of check paths for the specified king color.
 * @param king Color of the king (WHITE or BLACK).
 * @return std::vector<sqVector>* Pointer to vector containing check ray square paths.
 * @note Used to determine check evasion blocking and capture targets.
 */
std::vector<sqVector> *Board::getCheckPaths(Colors king)
{
    // Select check-path vector corresponding to the queried king color
    if (king == WHITE)
    {
        return &whiteCheckPaths;
    }
    else
    {
        return &blackCheckPaths;
    }
}

/**
 * @brief Calculates and updates all legal moves for the given color, and clears its protected-squares list.
 * @param pieceColor Color of pieces (WHITE or BLACK) to generate moves for.
 * @note Clears previous move and protection vectors, calls generateLegalMoves(), and populates whiteMoves or blackMoves.
 */
void Board::calculateAllMoves(Colors pieceColor)
{
    // Select destination move and protection vectors for the requested side
    mvVector *moves = (pieceColor == WHITE) ? &whiteMoves : &blackMoves;
    sqVector *protects = (pieceColor == WHITE) ? &whiteProtecting : &blackProtecting;

    // Reset cached move and protection lists before recomputing
    moves->clear();
    protects->clear();

    // Generate bitboard-validated legal moves and copy them into the persistent vector
    MoveList legalList;
    generateLegalMoves(legalList, pieceColor);
    moves->reserve(legalList.size());
    for (int i = 0; i < legalList.size(); ++i)
    {
        moves->push_back(legalList[i]);
    }
}

/**
 * @brief Returns a pointer to the vector of all legal moves for the specified color.
 * @param pieceColor Color of pieces (WHITE or BLACK) whose moves are retrieved.
 * @return mvVector* Pointer to vector containing legal Move objects.
 * @note Recalculates moves for the requested color before returning vector pointer.
 */
mvVector *Board::getAllMoves(Colors pieceColor)
{
    // Recompute legal moves so the returned vector reflects the current board state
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

/**
 * @brief Returns a pointer to the full move history vector.
 * @return mvVector* Pointer to vector of moves executed on this board.
 * @note Preserves chronological sequence of all executed moves.
 */
mvVector *Board::getMoveHistory()
{
    return &moveHistory;
}

/**
 * @brief Returns a pointer to the vector of squares protected by the specified color.
 * @param pieceColor Color of pieces (WHITE or BLACK) whose protected squares are queried.
 * @return sqVector* Pointer to vector of protected square indices.
 * @note Returns whiteProtecting or blackProtecting vector (currently cleared by calculateAllMoves).
 */
sqVector *Board::getAllProtected(Colors pieceColor)
{
    // Return pointer to the protection vector matching pieceColor
    if (pieceColor == WHITE)
    {
        return &whiteProtecting;
    }
    else
    {
        return &blackProtecting;
    }
}

/**
 * @brief Converts a FEN promotion character into its corresponding PieceTypes enum value.
 * @param c Promotion character ('q', 'r', 'b', 'n', case-insensitive).
 * @return PieceTypes Matching piece type enum, defaulting to QUEEN for unrecognized input.
 * @note Used by makeMove() and undoMove() to toggle promoted piece bitboards.
 */
static PieceTypes promoCharToType(char c)
{
    // Normalize character to lowercase before matching promotion piece type
    switch (tolower(c))
    {
        case 'q': return QUEEN;
        case 'r': return ROOK;
        case 'b': return BISHOP;
        case 'n': return KNIGHT;
        default:  return QUEEN;
    }
}

/**
 * @brief Returns the 4-bit castling-rights preservation mask for a touched board square.
 * @param sq Board square index (0-63) used as a move's origin or destination.
 * @return uint8_t 4-bit mask to AND with currentState.castlingRights to clear lost rights.
 * @note Clears bits for A8 (BQ), E8 (BK+BQ), H8 (BK), A1 (WQ), E1 (WK+WQ), and H1 (WK).
 */
static uint8_t getCastlingMask(Squares sq)
{
    // Lookup table clearing castling bits whenever a king or corner rook square is touched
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

/**
 * @brief Executes a move on the board, updating bitboards, state info, active color, and char board.
 * @param move Move object specifying start, end, promotion, castling, or en passant details.
 * @note Pushes previous state to history, handles captures/ep/castling/promotions, updates clocks and FEN active color.
 */
void Board::makeMove(Move move)
{
    // Save prior reversible state and move record for undoMove()
    stateHistory.push_back(currentState);
    moveHistory.push_back(move);

    Colors us = fen.activeColor;
    Colors them = (us == WHITE) ? BLACK : WHITE;

    PieceTypes pt = getPieceTypeAt(move.start);
    PieceTypes captured = getPieceTypeAt(move.end);

    // Record captured piece on currentState so undoMove() can restore it before popping stateHistory
    currentState.capturedPiece = captured;
    Squares oldEp = currentState.epSquare;
    uint8_t oldCastling = currentState.castlingRights;
    currentState.epSquare = INVALID;

    // --- Incremental Zobrist Hash Updates (Remove old state features) ---
    if (oldEp != INVALID)
    {
        currentState.zobristKey ^= Zobrist::enPassantKeys[oldEp % 8];
    }
    currentState.zobristKey ^= Zobrist::castlingKeys[oldCastling & 0xF];

    // Remove moving piece from start square
    currentState.zobristKey ^= Zobrist::pieceKeys[us][pt][move.start];

    // Move the piece from start to end in both piece and color bitboards via XOR
    Bitboard fromTo = (1ULL << move.start) | (1ULL << move.end);
    pieceBB[pt] ^= fromTo;
    colorBB[us] ^= fromTo;

    // Remove any normally captured enemy piece on the destination square
    if (captured != NUM_PIECES)
    {
        Bitboard capMask = (1ULL << move.end);
        pieceBB[captured] ^= capMask;
        colorBB[them] ^= capMask;
        currentState.zobristKey ^= Zobrist::pieceKeys[them][captured][move.end];
    }

    // Handle En Passant
    if (pt == PAWN && move.end == oldEp)
    {
        // Enemy pawn sits one rank behind the en passant target square
        Squares epCapSq = (Squares)(us == WHITE ? move.end + 8 : move.end - 8);
        Bitboard epMask = (1ULL << epCapSq);
        pieceBB[PAWN] ^= epMask;
        colorBB[them] ^= epMask;
        currentState.zobristKey ^= Zobrist::pieceKeys[them][PAWN][epCapSq];
    }

    // Handle Double Pawn Push
    if (pt == PAWN && std::abs((int)move.start - (int)move.end) == 16)
    {
        // Mark the skipped intermediate square as the new en passant target
        currentState.epSquare = (Squares)(((int)move.start + (int)move.end) / 2);
    }

    // Handle Promotion
    if (move.targetPromotion != '\0')
    {
        // Swap the pawn bit on the promotion square for the chosen piece type
        PieceTypes promoType = promoCharToType(move.targetPromotion);
        Bitboard endMask = (1ULL << move.end);
        pieceBB[PAWN] ^= endMask;
        pieceBB[promoType] ^= endMask;
        currentState.zobristKey ^= Zobrist::pieceKeys[us][promoType][move.end];
    }
    else
    {
        currentState.zobristKey ^= Zobrist::pieceKeys[us][pt][move.end];
    }

    // Handle Castling
    if (pt == KING && std::abs((int)move.start - (int)move.end) == 2)
    {
        // Relocate the corresponding rook between its corner and castled square
        Bitboard rookFromTo = 0ULL;
        Squares rStart = INVALID, rEnd = INVALID;
        if (move.end == G1)      { rookFromTo = (1ULL << H1) | (1ULL << F1); rStart = H1; rEnd = F1; }
        else if (move.end == C1) { rookFromTo = (1ULL << A1) | (1ULL << D1); rStart = A1; rEnd = D1; }
        else if (move.end == G8) { rookFromTo = (1ULL << H8) | (1ULL << F8); rStart = H8; rEnd = F8; }
        else if (move.end == C8) { rookFromTo = (1ULL << A8) | (1ULL << D8); rStart = A8; rEnd = D8; }
        pieceBB[ROOK] ^= rookFromTo;
        colorBB[us] ^= rookFromTo;

        currentState.zobristKey ^= Zobrist::pieceKeys[us][ROOK][rStart];
        currentState.zobristKey ^= Zobrist::pieceKeys[us][ROOK][rEnd];
    }

    // Clear castling rights if either origin or destination touches a king/rook home square
    currentState.castlingRights &= getCastlingMask(move.start) & getCastlingMask(move.end);

    // --- Incremental Zobrist Hash Updates (Add new state features) ---
    currentState.zobristKey ^= Zobrist::castlingKeys[currentState.castlingRights & 0xF];
    if (currentState.epSquare != INVALID)
    {
        currentState.zobristKey ^= Zobrist::enPassantKeys[currentState.epSquare % 8];
    }
    currentState.zobristKey ^= Zobrist::sideToMoveKey;

    // Reset fifty-move clock on pawn moves or captures; otherwise increment
    currentState.fiftyMoveRule = (pt == PAWN || captured != NUM_PIECES) ? 0 : currentState.fiftyMoveRule + 1;

    // Switch side to move and refresh the 64-char board cache
    fen.activeColor = them;
    setCharBoard();
}

/**
 * @brief Reverses the most recently executed move, restoring previous board bitboards and state.
 * @note Pops state/move history and cleanly reverts piece movements, captures, castling, and en passant.
 */
void Board::undoMove()
{
    // Guard against undoing when no moves have been recorded
    if (moveHistory.empty() || stateHistory.empty())
    {
        return;
    }

    // Pop the last move and restore the active color to the side that played it
    Move move = moveHistory.back();
    moveHistory.pop_back();

    Colors them = fen.activeColor;
    Colors us = (them == WHITE) ? BLACK : WHITE;
    fen.activeColor = us;

    // Pop the pre-move StateInfo snapshot (holds prior castling rights, ep square, clock)
    StateInfo prevState = stateHistory.back();
    stateHistory.pop_back();

    // Reverse Promotion
    if (move.targetPromotion != '\0')
    {
        // Convert the promoted piece on move.end back into a pawn before moving it back
        PieceTypes promoType = promoCharToType(move.targetPromotion);
        Bitboard endMask = (1ULL << move.end);
        pieceBB[promoType] ^= endMask;
        pieceBB[PAWN] ^= endMask;
    }

    PieceTypes pt = getPieceTypeAt(move.end);

    // Reverse Castling
    if (pt == KING && std::abs((int)move.start - (int)move.end) == 2)
    {
        // Return the rook from its castled square back to its starting corner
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
        // Restore any normally captured piece onto move.end using currentState.capturedPiece
        Bitboard capMask = (1ULL << move.end);
        pieceBB[currentState.capturedPiece] ^= capMask;
        colorBB[them] ^= capMask;
    }

    // Reverse En Passant
    if (pt == PAWN && move.end == prevState.epSquare)
    {
        // Restore the captured enemy pawn one rank behind the previous en passant square
        Squares epCapSq = (Squares)(us == WHITE ? move.end + 8 : move.end - 8);
        Bitboard epMask = (1ULL << epCapSq);
        pieceBB[PAWN] ^= epMask;
        colorBB[them] ^= epMask;
    }

    // Restore pre-move reversible state and refresh the 64-char board cache
    currentState = prevState;
    setCharBoard();
}

/**
 * @brief Evaluates current board position for terminal endgame conditions (checkmate, stalemate, 50-move rule, 3-fold repetition).
 * @return GameResults Result status enum (IN_PROGRESS, WHITE_WIN, BLACK_WIN, DRAW_STALEMATE, DRAW_50MOVES, DRAW_REPETITION).
 * @note Evaluates legal moves for active color and checks repetition/fifty-move clocks.
 */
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

    // Check for 3-fold repetition by walking move history backward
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

/**
 * @brief Processes all Endgame functionality and updates game status.
 * @note Evaluates terminal conditions and caches result in gameStatus.
 */
void Board::processEndgame()
{
    // Check if there is an endgame condition
    gameStatus = checkEndgame();
    // Leave loop/handler early while the game remains in progress
    if (gameStatus == IN_PROGRESS)
        return;

    // Logger::log("%s!\n", Chess::EndgameChars[gameStatus]);
}

/**
 * @brief Allocates and returns a FEN-based clone of the current board state.
 * @return Board* Heap-allocated pointer to a new Board initialized from getFenString(); caller assumes ownership.
 * @note Used for parallel search thread state isolation; does not copy moveHistory or stateHistory.
 */
Board *Board::clone()
{
    Board *newBoard = new Board(getFenString());
    return newBoard;
}
