//-------------------------------------------------------
//
// File: Move.h
// Author: Edward Koch
// Description: Holds the declaration of the Move Class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    04/08/23    Initial Creation of Move class
//-------------------------------------------------------
#ifndef MOVE_H
#define MOVE_H

#include "core/ChessTypes.h"
#include "core/Fen.h"

class Move
{
public:
    // Default Constructor
    Move();

    // Default Destructor
    ~Move();

    // Standard Move Information
    PieceTypes pieceMoved;
    Colors colorMoved;
    Squares start;
    Squares end;
    char rankDisambig;
    char fileDisambig;

    // Non-Reversible Move Information
    PieceTypes pieceCaptured;
    bool isEnPassant;
    Squares castledFrom;
    PieceTypes piecePromoted;
    char targetPromotion;

    // Board Information
    Fen oldFen;

    // @purpose: Prints the move in standard algebraic notation (SAN) via Logger.
    // @parameters: newline - true to append a newline after the move, false for a space
    // @return: None
    void printMove(bool newline);

    // @purpose: Prints all internal fields of the Move object for debugging via Logger.
    // @parameters: newline - true to append a newline at the end, false for a space
    // @return: None
    void printDebug(bool newline);

    // @purpose: Compares two Move objects for equality based on pieceMoved, start,
    //           end, and targetPromotion.
    // @parameters: m - the Move to compare against
    // @return: bool - true if the moves represent the same piece movement and promotion
    bool operator == (const Move& m);

private:

};

typedef std::vector<Move> mvVector;

#endif // MOVE_H
