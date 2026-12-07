/**
 * @file SlidingPiece.h
 * @author Edward Koch
 * @brief Declares the SlidingPiece class sharing ray-based move generation for Queen, Rook, and Bishop.
 *
 * Revision History:
 * - E. Koch | 04/07/23 | Initial Creation of SlidingPiece class
 */
#ifndef SLIDING_PIECE_H
#define SLIDING_PIECE_H

#include "pieces/Piece.h"

// Forward Declarations
class Board;

class SlidingPiece : public Piece
{
public:
    /**
     * @brief Constructs a SlidingPiece with its character identifier, color, and starting square.
     * @param idIn Base character identifier for the piece type.
     * @param colorIn Piece color (WHITE or BLACK).
     * @param posIn Initial board square position.
     */
    SlidingPiece(char idIn, Colors colorIn, Squares posIn);

    /**
     * @brief Destroys the SlidingPiece object.
     */
    ~SlidingPiece();

protected:
    enum Direction
    {
        UP,
        DOWN,
        LEFT,
        RIGHT,
        UP_LEFT,
        UP_RIGHT,
        DN_LEFT,
        DN_RIGHT
    };

    // The difference in board index coresponding to each direciton
    const int directionValues[DN_RIGHT + 1] =
    {
        -8, // Up
        8,  // Down
        -1, // Left
        1,  // Right
        -9, // Up Left
        -7, // Up Right
        7,  // Down Left
        9   // Down Right
    };

    /**
     * @brief Calculates all legal sliding moves, pins, checks, and protected squares along one ray direction.
     * @param board Pointer to the current Board state.
     * @param dir Ray direction to traverse.
     */
    void calculateSlidingMoves(Board* board, Direction dir);

private:

    /**
     * @brief Returns the file index that indicates board-edge wrap-around for a given ray direction.
     * @param dir Ray direction being traversed.
     * @return File index (0 or 7) triggering wrap-around termination, or 9 if vertical.
     */
    int getWrapFile(Direction dir);

    /**
     * @brief Populates file/rank disambiguation on a sliding move if another friendly piece of the same type can reach the target square.
     * @param charBoard 64-character board array to search for other matching pieces.
     * @param move Move object to update with disambiguation characters.
     */
    void addDisambiguations(const char* charBoard, Move& move);
};

#endif // SLIDING_PIECE_H
