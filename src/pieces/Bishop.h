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

class Bishop : public SlidingPiece
{
public:

    // Default Constructor
    Bishop(Colors colorIn, Squares posIn);

    // Default Destructor
    ~Bishop();

    // @purpose: Calculate all possible moves given a character representation of the boad
    // @parameters: Character Representation of the board, Color of piece that is moving
    // @return: None
    virtual void calculateMoves(Board* board, Colors turn);

private:

};

#endif //BISHOP_H
