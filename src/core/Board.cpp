//-------------------------------------------------------
//
// File: Board.h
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

PieceTypes Board::getPieceTypeAt(Squares sq) const {
    uint64_t mask = (1ULL << sq);
    if (!(getOccupied() & mask)) return NUM_PIECES;
    for (int t = 0; t < NUM_PIECES; ++t) {
        if (pieceBB[t] & mask) return (PieceTypes)t;
    }
    return NUM_PIECES;
}

Colors Board::getPieceColorAt(Squares sq) const {
    uint64_t mask = (1ULL << sq);
    if (colorBB[WHITE] & mask) return WHITE;
    if (colorBB[BLACK] & mask) return BLACK;
    return WHITE;
}

char Board::getPieceCharAt(Squares sq) const {
    PieceTypes type = getPieceTypeAt(sq);
    if (type == NUM_PIECES) return '-';
    Colors color = getPieceColorAt(sq);
    char c = '-';
    switch (type) {
        case PAWN: c = 'p'; break;
        case KNIGHT: c = 'n'; break;
        case BISHOP: c = 'b'; break;
        case ROOK: c = 'r'; break;
        case QUEEN: c = 'q'; break;
        case KING: c = 'k'; break;
        default: break;
    }
    return static_cast<char>((color == WHITE) ? toupper(c) : c);
}

bool Board::isSquareEmpty(Squares sq) const {
    return (getOccupied() & (1ULL << sq)) == 0;
}

bool Board::isSquareAttacked(Squares sq, Colors byColor) const {
    Colors enemyColor = byColor;
    Colors friendlyColor = (byColor == WHITE) ? BLACK : WHITE;

    if ((Attacks::getPawnAttacks(friendlyColor, sq) & pieceBB[PAWN] & colorBB[enemyColor]) != 0) {
        return true;
    }
    if ((Attacks::getKnightAttacks(sq) & pieceBB[KNIGHT] & colorBB[enemyColor]) != 0) {
        return true;
    }
    if ((Attacks::getKingAttacks(sq) & pieceBB[KING] & colorBB[enemyColor]) != 0) {
        return true;
    }
    if ((Attacks::getBishopAttacks(sq, getOccupied()) & (pieceBB[BISHOP] | pieceBB[QUEEN]) & colorBB[enemyColor]) != 0) {
        return true;
    }
    if ((Attacks::getRookAttacks(sq, getOccupied()) & (pieceBB[ROOK] | pieceBB[QUEEN]) & colorBB[enemyColor]) != 0) {
        return true;
    }

    return false;
}

bool Board::isInCheck(Colors color) const {
    Squares kingSq = getKingSquare(color);
    if (kingSq == INVALID || kingSq > H1) {
        return false;
    }
    return isSquareAttacked(kingSq, (color == WHITE) ? BLACK : WHITE);
}

Squares Board::getKingSquare(Colors color) const {
    uint64_t kingBB = pieceBB[KING] & colorBB[color];
    if (!kingBB) {
        return INVALID;
    }
    return (Squares)BitboardUtils::getLSB(kingBB);
}

void Board::syncBitboardsFromBoard() {
    currentState.castlingRights = 0;
    if (fen.kingCastleWhite)  currentState.castlingRights |= (1 << 0);
    if (fen.queenCastleWhite) currentState.castlingRights |= (1 << 1);
    if (fen.kingCastleBlack)  currentState.castlingRights |= (1 << 2);
    if (fen.queenCastleBlack) currentState.castlingRights |= (1 << 3);
    currentState.epSquare = (Squares)fen.enPassantTarget;
    currentState.fiftyMoveRule = fen.halfmoveClock;
}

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

//@purpose: Moves a piece from one square to another
// @parameters: Move object with all move information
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

// @purpose: Un-makes the last move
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

// @purpose: Checks for an ending condition
// @parameters: None
// @return: Enumeration of game ends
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
// @purpose: Clones the current board state
// @parameters: None
// @return: A new board object representing the exact state
Board *Board::clone()
{
    Board *newBoard = new Board(getFenString());
    return newBoard;
}
