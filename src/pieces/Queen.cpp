//-------------------------------------------------------
//
// File: Piece.h
// Author: Edward Koch
// Description: Holds the definition of the Piece Class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    03/04/23    Initial Creation of Queen class
//-------------------------------------------------------
#include <cctype>

#include "pieces/Queen.h"

/**
 * @brief Default constructor for the Queen class.
 * @param colorIn The color of the queen.
 * @param posIn The initial position of the queen on the board.
 */
Queen::Queen(Colors colorIn, Squares posIn)
    : SlidingPiece('q', colorIn, posIn)
{
    type = QUEEN;
}

/**
 * @brief Default destructor for the Queen class.
 */
Queen::~Queen()
{

}

/**
 * @brief Calculate all possible moves for the queen.
 * @param board Pointer to the board object representing the current game state.
 * @param turn The color of the piece that is moving.
 */
void Queen::calculateMoves(Board* board, Colors turn)
{
    (void)board;
    (void)turn;
    // Clear the current move vector
    moves.clear();
    moves.reserve(16);
    protecting.clear();
    protecting.reserve(8);

    // Calculate moves in all possible directions
    calculateSlidingMoves(board, UP);        // Calculate moves upwards
    calculateSlidingMoves(board, DOWN);      // Calculate moves downwards
    calculateSlidingMoves(board, LEFT);      // Calculate moves to the left
    calculateSlidingMoves(board, RIGHT);     // Calculate moves to the right
    calculateSlidingMoves(board, UP_LEFT);   // Calculate moves diagonally up-left
    calculateSlidingMoves(board, UP_RIGHT);  // Calculate moves diagonally up-right
    calculateSlidingMoves(board, DN_LEFT);   // Calculate moves diagonally down-left
    calculateSlidingMoves(board, DN_RIGHT);  // Calculate moves diagonally down-right
}
