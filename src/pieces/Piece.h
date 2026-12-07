/**
 * @file Piece.h
 * @author Edward Koch
 * @brief Declares the Piece base class for piece state, pin tracking, and move validation.
 *
 * Revision History:
 * - E. Koch | 03/03/23 | Initial Creation of Piece class
 */
#ifndef PIECE_H
#define PIECE_H

#include "core/ChessTypes.h"
#include "core/Board.h"
#include "core/Move.h"

class Piece
{
public:
    /**
     * @brief Constructs a Piece with its character identifier, color, and starting square.
     * @param idIn Base character identifier for the piece type.
     * @param colorIn Piece color (WHITE or BLACK).
     * @param posIn Initial board square position.
     */
    Piece(char idIn, Colors colorIn, Squares posIn);

    /**
     * @brief Destroys the Piece object.
     */
    virtual ~Piece() = default;

    /**
     * @brief Gets the character representation of this piece (uppercase for White, lowercase for Black).
     * @return Character identifier of this piece.
     */
    char getCharId();

    /**
     * @brief Gets the piece type enum value.
     * @return PieceTypes enum value for this piece.
     */
    PieceTypes getType();

    /**
     * @brief Gets the color of this piece.
     * @return Colors enum value (WHITE or BLACK).
     */
    Colors getColor();

    /**
     * @brief Gets the current board square of this piece.
     * @return Squares position of this piece.
     */
    Squares getPos();

    /**
     * @brief Sets the hasMoved flag (used when undoing moves).
     * @param moved True if the piece has previously moved, false otherwise.
     */
    void setHasMoved(bool moved);

    /**
     * @brief Calculates all legal moves and protected squares for this piece on the given board.
     * @param board Pointer to the current Board state.
     * @param turn Active color to move.
     */
    virtual void calculateMoves(Board* board, Colors turn) = 0;

    /**
     * @brief Gets a pointer to the vector of generated moves for this piece.
     * @return Pointer to this piece's mvVector of moves.
     */
    mvVector* getMoves();

    /**
     * @brief Checks whether a target square appears as an ending square in this piece's moves.
     * @param sq Target square to check.
     * @return True if sq is a valid ending square for this piece, false otherwise.
     */
    bool isSquareInMoves(Squares sq);

    /**
     * @brief Gets a pointer to the vector of squares protected by this piece.
     * @return Pointer to this piece's sqVector of protected squares.
     */
    sqVector* getProtecting();

    /**
     * @brief Sets the pinned ray path restricting this piece's movement.
     * @param pinPath Vector of squares along the pin ray.
     */
    void setPin(sqVector pinPath);

    /**
     * @brief Clears the pinned ray path for this piece between moves.
     */
    void clearPin();

    /**
     * @brief Updates this piece's position to a new square and marks it as moved.
     * @param newPos Destination square for the piece.
     */
    void makeMove(Squares newPos);

    /**
     * @brief Logs all generated destination squares for this piece.
     */
    void printMoves();

    /**
     * @brief Logs detailed internal state of this piece for debugging.
     */
    void printPiece();

protected:
    // Character representaiton of a piece
    char charId;

    PieceTypes type;

    // Holds the piece color (WHITE or BLACK)
    Colors color;

    // Determines if this piece has moved yet
    bool hasMoved;

    // Holds the position of the piece
    Squares position;

    // Holds all current possible moves 
    mvVector moves;
    sqVector protecting;

    // Holds the path of an attacking piece to the friendly king through this piece(if one exists)
    sqVector pinnedPath;

    /**
     * @brief Checks whether a candidate move respects pins and resolves any active checks.
     * @param board Pointer to the current Board state.
     * @param potentialMove Destination square to validate.
     * @return True if the move is legal, false otherwise.
     */
    bool isLegalMove(Board* board, Squares potentialMove);

    /**
     * @brief Creates a Move object for the given destination square and appends it to moves.
     * @param potentialMove Destination square index.
     */
    void addMove(int potentialMove);

private:


};

#endif // PIECE_H

