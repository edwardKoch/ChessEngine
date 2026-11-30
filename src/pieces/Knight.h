//-------------------------------------------------------
//
// File: Knight.h
// Author: Edward Koch
// Description: Holds the declaration of the Knight class.
//              Knights move in an 'L'-shape: two squares in one direction
//              and one square perpendicular. They can jump over other pieces.
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    03/04/23    Initial Creation of Knight class
//-------------------------------------------------------
#ifndef KNIGHT_H
#define KNIGHT_H


#include "pieces/Piece.h"

class Knight : public Piece
{
public:

    // Default Constructor
    Knight(Colors colorIn, Squares posIn);

    // Default Destructor
    ~Knight();

    // @purpose: Calculate all possible moves given a character representation of the boad
    // @parameters: Character Representation of the board, Color of piece that is moving
    // @return: None
    virtual void calculateMoves(Board* board, Colors turn);

private:

    // @purpose: Check if any other of the same piece could move to the same square
    // @parameters: Char board to search, Move to update
    // @return: None
    void addDisambiguations(const char* charBoard, Move& move);

};

#endif //KNIGHT_H
