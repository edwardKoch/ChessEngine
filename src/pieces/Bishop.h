//-------------------------------------------------------
//
// File: Bishop.h
// Author: Edward Koch
// Description: Holds the declaration of the Bishop class.
//              Bishops slide diagonally any number of squares along the four
//              diagonal rays (up-left, up-right, down-left, down-right), stopping
//              when they hit the board edge or an occupied square (capturing if enemy).
//              Movement is delegated to SlidingPiece::calculateSlidingMoves().
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    03/04/23    Initial Creation of Bishop class
//-------------------------------------------------------
#ifndef BISHOP_H
#define BISHOP_H

#include "pieces/SlidingPiece.h"

/**
 * @brief Represents a Bishop chess piece.
 * @details Bishops slide diagonally any number of squares along the four
 *          diagonal rays (up-left, up-right, down-left, down-right), stopping
 *          when they hit the board edge or an occupied square (capturing if enemy).
 *          Movement is delegated to SlidingPiece::calculateSlidingMoves().
 */
class Bishop : public SlidingPiece
{
public:

    /**
     * @brief Default constructor for the Bishop class.
     * @param colorIn The color of the bishop.
     * @param posIn The initial position of the bishop on the board.
     */
    Bishop(Colors colorIn, Squares posIn);

    /**
     * @brief Default destructor for the Bishop class.
     */
    ~Bishop();

    /**
     * @brief Calculates all possible moves for the bishop.
     * @param board Pointer to the board object representing the current game state.
     * @param turn The color of the piece that is moving.
     */
    virtual void calculateMoves(Board* board, Colors turn);

private:

};

#endif //BISHOP_H
