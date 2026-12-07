/**
 * @file Pawn.h
 * @author Edward Koch
 * @brief Declares the Pawn class for forward pushes, captures, en passant, and promotion.
 *
 * Revision History:
 * - E. Koch | 03/04/23 | Initial Creation of Pawn class
 */
#ifndef PAWN_H
#define PAWN_H

#include "pieces/Piece.h"

class Pawn : public Piece
{
public:

    /**
     * @brief Constructs a Pawn piece with its color and starting square.
     * @param colorIn Piece color (WHITE or BLACK).
     * @param posIn Initial board square position.
     */
    Pawn(Colors colorIn, Squares posIn);

    /**
     * @brief Destroys the Pawn object.
     */
    ~Pawn();

    /**
     * @brief Calculates all legal Pawn pushes, captures, en passant captures, and promotions.
     * @param board Pointer to the current Board state.
     * @param turn Active color to move.
     */
    virtual void calculateMoves(Board* board, Colors turn);

private:
    /**
     * @brief Verifies that an en passant capture does not expose the friendly King to a horizontal rank check.
     * @param end Destination en passant square index.
     * @param board Pointer to the current Board state.
     * @return True if the en passant capture leaves the King safe, false otherwise.
     */
    bool safeEnPassant(int end, Board* board);

    /**
     * @brief Adds pawn moves to the move list, expanding into all 4 promotion choices on the back rank.
     * @param end Destination square index.
     */
    void addPawnMoves(int end);

};

#endif //PAWN_H
