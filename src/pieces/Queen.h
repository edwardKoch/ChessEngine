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

class Queen : public SlidingPiece
{
public:

    // Default Constructor
    Queen(Colors colorIn, Squares posIn);

    // Default Destructor
    ~Queen();

    // @purpose: Calculate all possible moves given a character representation of the boad
    // @parameters: Character Representation of the board, Color of piece that is moving
    // @return: None
    virtual void calculateMoves(Board* board, Colors turn);

private:

};

#endif //QUEEN_H
