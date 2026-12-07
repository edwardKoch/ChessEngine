/**
 * @file MoveList.h
 * @author Edward Koch
 * @brief Declares and implements the fixed-capacity stack-allocated MoveList container.
 */
#pragma once
#include "core/ChessTypes.h"
#include "core/Move.h"

/**
 * @brief A fixed-capacity, stack-allocated container for Move objects used during move generation.
 * 
 * Using a fixed-size array (max 256 moves) instead of std::vector avoids heap allocations during the recursive search,
 * which is critical for performance in the alpha-beta tree.
 */
class MoveList {
private:
    Move moves[256];   // Fixed-size array – no heap allocation during search
    int count;         // Number of moves currently stored

public:
    /**
     * @brief Constructs an empty MoveList with zero moves.
     */
    MoveList() : count(0) {}

    /**
     * @brief Appends a move to the list.
     * 
     * Silently drops the move if the list is already at capacity (256).
     * 
     * @param m The Move to add.
     */
    void add(Move m) {
        if (count < 256) {
            moves[count++] = m; // Add move to the list if not at capacity
        }
    }

    /**
     * @brief Returns the number of moves currently in the list.
     * 
     * @return int - move count.
     */
    int size() const { return count; }

    /**
     * @brief Returns true if the list contains no moves.
     * 
     * @return bool - true when count == 0.
     */
    bool empty() const { return count == 0; }

    /**
     * @brief Provides begin iterator for range-based for-loop.
     * 
     * @return Move* - pointer to the first move.
     */
    Move* begin() { return moves; }

    /**
     * @brief Provides end iterator for range-based for-loop.
     * 
     * @return Move* - pointer to the position after the last move.
     */
    Move* end()   { return moves + count; }

    /**
     * @brief Provides begin iterator for range-based for-loop (const version).
     * 
     * @return const Move* - pointer to the first move.
     */
    const Move* begin() const { return moves; }

    /**
     * @brief Provides end iterator for range-based for-loop (const version).
     * 
     * @return const Move* - pointer to the position after the last move.
     */
    const Move* end()   const { return moves + count; }

    /**
     * @brief Provides index-based access to a move.
     * 
     * @param index Position in the list (0-based, unchecked).
     * @return Reference to the Move at that position.
     */
    Move& operator[](int index)             { return moves[index]; }

    /**
     * @brief Provides index-based access to a move (const version).
     * 
     * @param index Position in the list (0-based, unchecked).
     * @return Reference to the Move at that position.
     */
    const Move& operator[](int index) const { return moves[index]; }
};

/**
 * @brief Captures all board state that changes with a move and must be saved before makeMove() and restored by undoMove().
 * 
 * Fields:
 *   castlingRights - 4-bit mask: bit0=WK-side, bit1=WQ-side, bit2=BK-side, bit3=BQ-side
 *   epSquare       - en passant target square; INVALID when no en passant is possible
 *   fiftyMoveRule  - halfmove clock counting plies since last pawn move or capture
 *   capturedPiece  - type of piece captured this move; NUM_PIECES if no capture
 *   zobristKey     - Zobrist hash of the board state at this point (for repetition detection)
 */
struct StateInfo {
    uint8_t    castlingRights;   // Bits: 1=WK, 2=WQ, 4=BK, 8=BQ
    Squares    epSquare;         // En passant target square; INVALID if none
    int        fiftyMoveRule;    // Halfmove clock (reset on pawn moves and captures)
    PieceTypes capturedPiece;    // Type of piece captured; NUM_PIECES if no capture
    uint64_t   zobristKey;       // Zobrist hash used for 3-fold repetition detection
};
