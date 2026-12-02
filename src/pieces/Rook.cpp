//-------------------------------------------------------
//
// File: Rook.cpp
// Author: Edward Koch
// Description: Holds the definition of the Rook Class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    03/04/23    Initial Creation of Rook class
//-------------------------------------------------------
#include <cctype>

#include "core/ChessTypes.h"
#include "pieces/Rook.h"

/**
 * @brief Default constructor for the Rook class.
 * @param colorIn The color of the rook.
 * @param posIn The initial position of the rook on the board.
 */
Rook::Rook(Colors colorIn, Squares posIn)
    : SlidingPiece('r', colorIn, posIn)
{
    type = ROOK;
}

/**
 * @brief Default destructor for the Rook class.
 */
Rook::~Rook()
{

}

/**
 * @brief Calculates all possible moves for the rook.
 * @param board Pointer to the board object representing the current game state.
 * @param turn The color of the piece that is moving.
 */
void Rook::calculateMoves(Board* board, Colors turn)
{
    (void)board;
    (void)turn;
    // Clear the current move vector
    moves.clear();
    moves.reserve(16);
    protecting.clear();
    protecting.reserve(8);

    // Calculate moves in all possible directions
    calculateSlidingMoves(board, UP);
    calculateSlidingMoves(board, DOWN);
    calculateSlidingMoves(board, LEFT);
    calculateSlidingMoves(board, RIGHT);
}
