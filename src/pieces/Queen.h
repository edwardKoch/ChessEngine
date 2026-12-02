//-------------------------------------------------------
//
// File: Queen.h
// Author: Edward Koch
// Description: Holds the declaration of the Queen class.
//              Queens combine the movement of a rook and bishop: they slide
//              along all eight rays (four orthogonal + four diagonal) any number
//              of squares. Movement is delegated to SlidingPiece::calculateSlidingMoves().
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    03/04/23    Initial Creation of Queen class
//-------------------------------------------------------
#ifndef QUEEN_H
#define QUEEN_H

#include "pieces/SlidingPiece.h"

/**
 * @brief Represents a Queen chess piece.
 * Queens combine the movement of a rook and bishop: they slide
 * along all eight rays (four orthogonal + four diagonal) any number
 * of squares. Movement is delegated to SlidingPiece::calculateSlidingMoves().
 */
class Queen : public SlidingPiece
{
public:

    /**
     * @brief Default constructor for the Queen class.
     * @param colorIn The color of the queen.
     * @param posIn The initial position of the queen on the board.
     */
    Queen(Colors colorIn, Squares posIn);

    /**
     * @brief Default destructor for the Queen class.
     */
    ~Queen();

    /**
     * @brief Calculate all possible moves for the queen.
     * @param board Pointer to the board object representing the current game state.
     * @param turn The color of the piece that is moving.
     */
    virtual void calculateMoves(Board* board, Colors turn);

private:

};

#endif //QUEEN_H
