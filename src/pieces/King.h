/**
 * @file King.h
 * @author Edward Koch
 * @brief Declares the King class for single-square movement and castling.
 *
 * Revision History:
 * - E. Koch | 03/04/23 | Initial Creation of King class
 */
#ifndef KING_H
#define KING_H

#include "pieces/Piece.h"

class King : public Piece
{
public:

    /**
     * @brief Constructs a King piece with its color and starting square.
     * @param colorIn Piece color (WHITE or BLACK).
     * @param posIn Initial board square position.
     */
    King(Colors colorIn, Squares posIn);

    /**
     * @brief Destroys the King object.
     */
    ~King();

    /**
     * @brief Calculates all legal King moves including single-square steps and castling.
     * @param board Pointer to the current Board state.
     * @param turn Active color to move.
     */
    virtual void calculateMoves(Board* board, Colors turn);

private:

};

#endif //KING_H
