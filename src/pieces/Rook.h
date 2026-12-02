//-------------------------------------------------------
//
// File: Rook.h
// Author: Edward Koch
// Description: Holds the declaration of the Rook class.
//              Rooks slide orthogonally any number of squares along the four
//              cardinal rays (up, down, left, right), stopping when they hit
//              the board edge or an occupied square (capturing if enemy).
//              Movement is delegated to SlidingPiece::calculateSlidingMoves().
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    03/04/23    Initial Creation of Rook class
//-------------------------------------------------------
#ifndef ROOK_H
#define ROOK_H

#include "pieces/SlidingPiece.h"

/**
 * @brief Represents a Rook chess piece.
 * Rooks slide orthogonally any number of squares along the four
 * cardinal rays (up, down, left, right), stopping when they hit
 * the board edge or an occupied square (capturing if enemy).
 * Movement is delegated to SlidingPiece::calculateSlidingMoves().
 */
class Rook : public SlidingPiece
{
public:

    /**
     * @brief Default constructor for the Rook class.
     * @param colorIn The color of the rook.
     * @param posIn The initial position of the rook on the board.
     */
    Rook(Colors colorIn, Squares posIn);

    /**
     * @brief Default destructor for the Rook class.
     */
    ~Rook();

    /**
     * @brief Calculates all possible moves for the rook.
     * @param board Pointer to the board object representing the current game state.
     * @param turn The color of the piece that is moving.
     */
    virtual void calculateMoves(Board* board, Colors turn);

private:

};

#endif //ROOK_H
