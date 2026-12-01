//-------------------------------------------------------
//
// File: Move.h
// Author: Edward Koch
// Description: Holds the declaration of the Move Class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    04/08/23    Initial Creation of Move class
//-------------------------------------------------------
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

    // @purpose: Prints the move in standard algebraic notation (SAN) via Logger.
    // @parameters: newline - true to append a newline after the move, false for a space
    // @return: None
    void printMove(bool newline);

    // @purpose: Prints all internal fields of the Move object for debugging via Logger.
    // @parameters: newline - true to append a newline at the end, false for a space
    // @return: None
    void printDebug(bool newline);

    // @purpose: Compares two Move objects for equality based on pieceMoved, start,
    //           end, and targetPromotion.
    // @parameters: m - the Move to compare against
    // @return: bool - true if the moves represent the same piece movement and promotion
    bool operator == (const Move& m);

private:

};

typedef std::vector<Move> mvVector;

#endif // MOVE_H
