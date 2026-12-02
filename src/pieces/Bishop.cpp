//-------------------------------------------------------
//
// File: Piece.h
// Author: Edward Koch
// Description: Holds the definition of the Piece Class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    03/04/23    Initial Creation of Bishop class
//-------------------------------------------------------
#include <cctype>

#include "pieces/Bishop.h"

/**
 * @brief Default constructor for the Bishop class.
 * @param colorIn The color of the bishop.
 * @param posIn The initial position of the bishop on the board.
 */
Bishop::Bishop(Colors colorIn, Squares posIn)
    : SlidingPiece('b', colorIn, posIn)
{
    type = BISHOP;
}

/**
 * @brief Default destructor for the Bishop class.
 */
Bishop::~Bishop()
{

}

/**
 * @brief Calculates all possible moves for the bishop.
 * @param board Pointer to the board object representing the current game state.
 * @param turn The color of the piece that is moving.
 */
void Bishop::calculateMoves(Board* board, Colors turn)
{
    (void)board;
    (void)turn;
    // Clear the current move vector
    moves.clear();
    moves.reserve(16);
    protecting.clear();
    protecting.reserve(8);

    // Calculate moves in all possible directions
    calculateSlidingMoves(board, UP_LEFT);
    calculateSlidingMoves(board, UP_RIGHT);
    calculateSlidingMoves(board, DN_LEFT);
    calculateSlidingMoves(board, DN_RIGHT);
}
