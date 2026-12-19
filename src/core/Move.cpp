/**
 * @file Move.cpp
 * @author Edward Koch
 * @brief Implements the Move class representing a chess move and its metadata.
 *
 * Revision History:
 * - E. Koch | 04/08/23 | Initial Creation of Move class
 */
#include <cctype>

#include "core/Logger.h"
#include "Move.h"

namespace {
/**
 * @brief Converts a PieceTypes enum value to its uppercase algebraic notation character.
 * @param pt Piece type enum value.
 * @return Uppercase character ('P', 'N', 'B', 'R', 'Q', 'K'), or '?' if invalid.
 */
char pieceTypeToChar(PieceTypes pt)
{
    // Map PieceTypes enum to standard algebraic piece letter
    switch (pt)
    {
        case PAWN:   return 'P';
        case KNIGHT: return 'N';
        case BISHOP: return 'B';
        case ROOK:   return 'R';
        case QUEEN:  return 'Q';
        case KING:   return 'K';
        default:     return '?';
    }
}
}

/**
 * @brief Constructs a new Move object with default values.
 */
Move::Move()
    : pieceMoved(NUM_PIECES),
      colorMoved(WHITE),
      start(INVALID),
      end(INVALID),
      rankDisambig(0),
      fileDisambig(0),
      pieceCaptured(NUM_PIECES),
      isEnPassant(false),
      castledFrom(INVALID),
      piecePromoted(NUM_PIECES),
      targetPromotion('\0'),
      oldFen()
{

}

/**
 * @brief Constructs a new Move object with starting and ending squares.
 * @param startSquare Starting square.
 * @param endSquare Ending square.
 */
Move::Move(Squares startSquare, Squares endSquare)
    : pieceMoved(NUM_PIECES),
      colorMoved(WHITE),
      start(startSquare),
      end(endSquare),
      rankDisambig(0),
      fileDisambig(0),
      pieceCaptured(NUM_PIECES),
      isEnPassant(false),
      castledFrom(INVALID),
      piecePromoted(NUM_PIECES),
      targetPromotion('\0'),
      oldFen()
{

}

/**
 * @brief Constructs a new Move object with starting square, ending square, and target promotion.
 * @param startSquare Starting square.
 * @param endSquare Ending square.
 * @param promotion Promotion character ('Q', 'R', 'B', 'N', 'q', 'r', 'b', 'n').
 */
Move::Move(Squares startSquare, Squares endSquare, char promotion)
    : pieceMoved(NUM_PIECES),
      colorMoved(WHITE),
      start(startSquare),
      end(endSquare),
      rankDisambig(0),
      fileDisambig(0),
      pieceCaptured(NUM_PIECES),
      isEnPassant(false),
      castledFrom(INVALID),
      piecePromoted(NUM_PIECES),
      targetPromotion(promotion),
      oldFen()
{

}




/**
 * @brief Destroys the Move object.
 */
Move::~Move()
{

}

/**
 * @brief Prints the move in standard algebraic notation (SAN) via Logger.
 * @param newline True to append a newline after the move, false for a trailing space.
 */
void Move::printMove(bool newline)
{
    // Print the move number if white
    if (colorMoved == WHITE)
    {
        Logger::log("%i. ", oldFen.fullmoveNumber);
    }
    // Handle Castles specially
    if (castledFrom != INVALID)
    {
        // Print Kingside Castle
        if (start < end)
        {
            Logger::log("O-O");
        }
        // Print Queenside Castle
        else
        {
            Logger::log("O-O-O");
        }

        // Print a newline or space
        if (newline)
        {
            Logger::log("\n");
        }
        else
        {
            Logger::log(" ");
        }
        return;
    }
    
    // For non-pawns, print the character id of the piece
    if (pieceMoved != PAWN)
    {
        Logger::log("%c", pieceTypeToChar(pieceMoved));
    }
    else
    {
        // for Pawn captures, print the file identifier first
        if (pieceCaptured != NUM_PIECES)
        {
            Logger::log("%c", tolower(Chess::File[start % Chess::NumFiles]));
        }
    }

    // Add the File disambiguation
    if (fileDisambig != 0)
    {
        Logger::log("%c", tolower(fileDisambig));
    }

    // Add the Rank disambiguation
    if (rankDisambig != 0)
    {
        Logger::log("%c", tolower(rankDisambig));
    }

    // If there was a capture, print an 'x'
    if (pieceCaptured != NUM_PIECES)
    {
        Logger::log("x");
    }

    // Print the square that was moved to
    Logger::log("%c%c", tolower(Chess::File[end % Chess::NumFiles]), 
                        Chess::Rank[end / Chess::NumRanks]);

    // If the move was En-Passant, specify with 'e.p.'
    if (isEnPassant)
    {
        Logger::log("e.p.");
    }

    // If there was a pawn promotion, specify the piece chose
    if (piecePromoted != NUM_PIECES)
    {
        Logger::log("=%c", pieceTypeToChar(piecePromoted));
    }

    // Print a newline or space
    if (newline)
    {
        Logger::log("\n");
    }
    else
    {
        Logger::log(" ");
    }
}

/**
 * @brief Prints all internal fields of the Move object for debugging via Logger.
 * @param newline True to append a newline at the end, false for a trailing space.
 */
void Move::printDebug(bool newline)
{
    // Log each internal move field for diagnostics
    Logger::log("PieceMoved: %i (Color: %i)\n", pieceMoved, colorMoved);
    Logger::log("Start: %s\n", Chess::SquareChars[start]);
    Logger::log("End: %s\n", Chess::SquareChars[end]);
    Logger::log("PieceCaptured: %i\n", pieceCaptured);
    Logger::log("isEnPassant: %i\n", isEnPassant);
    Logger::log("castledFrom: %i\n", castledFrom);
    Logger::log("piecePromoted: %i\n", piecePromoted);
    Logger::log("targetPromotion: %c\n", targetPromotion);

    // Print a newline or space
    if (newline)
    {
        Logger::log("\n");
    }
    else
    {
        Logger::log(" ");
    }
}

/**
 * @brief Compares two Move objects for equality based on pieceMoved, start, end, and targetPromotion.
 * @param m The Move to compare against.
 * @return True if the moves represent the same piece movement and promotion.
 */
bool Move::operator == (const Move& m) 
{
    // Match core movement and promotion fields; ignore metadata/disambiguation
    return (m.pieceMoved == pieceMoved &&
            m.start == start &&
            m.end == end &&
            m.targetPromotion == targetPromotion);
}
