/**
 * @file Move.h
 * @author Edward Koch
 * @brief Declares the Move class representing a chess move and its metadata.
 *
 * Revision History:
 * - E. Koch | 04/08/23 | Initial Creation of Move class
 */
#ifndef MOVE_H
#define MOVE_H

#include "core/ChessTypes.h"
#include "core/Fen.h"

/**
 * @brief Represents a move in a chess game.
 */
class Move
{
public:
    // Default Constructor
    /**
     * @brief Constructs a new Move object with default values.
     */
    Move();

    /**
     * @brief Constructs a new Move object with starting and ending squares.
     * @param startSquare Starting square.
     * @param endSquare Ending square.
     */
    Move(Squares startSquare, Squares endSquare);

    /**
     * @brief Constructs a new Move object with starting square, ending square, and target promotion.
     * @param startSquare Starting square.
     * @param endSquare Ending square.
     * @param promotion Promotion character ('Q', 'R', 'B', 'N', 'q', 'r', 'b', 'n').
     */
    Move(Squares startSquare, Squares endSquare, char promotion);



    // Default Destructor
    /**
     * @brief Destroys the Move object.
     */
    ~Move();

    // Standard Move Information
    PieceTypes pieceMoved;  // Type of the piece that was moved
    Colors colorMoved;      // Color of the piece that was moved
    Squares start;           // Starting square of the move
    Squares end;             // Ending square of the move
    char rankDisambig;      // Rank disambiguation character
    char fileDisambig;      // File disambiguation character

    // Non-Reversible Move Information
    PieceTypes pieceCaptured; // Type of the piece captured (if any)
    bool isEnPassant;        // True if the move is an en passant capture
    Squares castledFrom;     // Starting square of the castling move (if any)
    PieceTypes piecePromoted; // Type of the piece promoted to (if any)
    char targetPromotion;     // Target promotion character (if any)

    // Board Information
    Fen oldFen;             // FEN representation of the board before the move

    /**
     * @brief Prints the move in standard algebraic notation (SAN) via Logger.
     * @param newline True to append a newline after the move, false for a trailing space.
     */
    void printMove(bool newline);

    /**
     * @brief Prints all internal fields of the Move object for debugging via Logger.
     * @param newline True to append a newline at the end, false for a trailing space.
     */
    void printDebug(bool newline);

    /**
     * @brief Compares two Move objects for equality based on pieceMoved, start, end, and targetPromotion.
     * @param m The Move to compare against.
     * @return True if the moves represent the same piece movement and promotion.
     */
    bool operator == (const Move& m);

private:

};

typedef std::vector<Move> mvVector;

#endif // MOVE_H
