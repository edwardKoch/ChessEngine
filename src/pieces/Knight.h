/**
 * @file Knight.h
 * @author Edward Koch
 * @brief Declares the Knight class for L-shaped jumping movement.
 *
 * Revision History:
 * - E. Koch | 03/04/23 | Initial Creation of Knight class
 */
#ifndef KNIGHT_H
#define KNIGHT_H


#include "pieces/Piece.h"

class Knight : public Piece
{
public:

    /**
     * @brief Constructs a Knight piece with its color and starting square.
     * @param colorIn Piece color (WHITE or BLACK).
     * @param posIn Initial board square position.
     */
    Knight(Colors colorIn, Squares posIn);

    /**
     * @brief Destroys the Knight object.
     */
    ~Knight();

    /**
     * @brief Calculates all legal Knight L-shaped jump moves and protected squares.
     * @param board Pointer to the current Board state.
     * @param turn Active color to move.
     */
    virtual void calculateMoves(Board* board, Colors turn);

private:

    /**
     * @brief Populates file/rank disambiguation on a Knight move if another friendly Knight can reach the target square.
     * @param charBoard 64-character board array to search for other Knights.
     * @param move Move object to update with disambiguation characters.
     */
    void addDisambiguations(const char* charBoard, Move& move);

};

#endif //KNIGHT_H
