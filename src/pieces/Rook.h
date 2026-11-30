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

class Rook : public SlidingPiece
{
public:

    // Default Constructor
    Rook(Colors colorIn, Squares posIn);

    // Default Destructor
    ~Rook();

    // @purpose: Calculate all possible moves given a character representation of the boad
    // @parameters: Character Representation of the board, Color of piece that is moving
    // @return: None
    virtual void calculateMoves(Board* board, Colors turn);

private:

};

#endif //ROOK_H
