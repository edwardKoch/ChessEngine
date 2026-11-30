//-------------------------------------------------------
//
// File: MoveList.h
// Author: Edward Koch
// Description: Declares the MoveList class – a fixed-capacity, stack-allocated
//              container for Move objects used during move generation.
//
//              Using a fixed-size array (max 256 moves) instead of std::vector
//              avoids heap allocations during the recursive search, which is
//              critical for performance in the alpha-beta tree.
//
//              Also declares the StateInfo struct which captures the board
//              state information that must be saved before making a move and
//              restored when that move is undone.
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    (orig)    Initial Creation of MoveList and StateInfo
//-------------------------------------------------------
#pragma once
#include "core/ChessTypes.h"
#include "core/Move.h"

// -------------------------------------------------------------------------
// MoveList: stack-allocated move container for the bitboard move generator.
// 256 is sufficient because the maximum number of legal moves in any chess
// position is around 218; 256 provides a comfortable margin.
// -------------------------------------------------------------------------
class MoveList {
private:
    Move moves[256];   // Fixed-size array – no heap allocation during search
    int count;         // Number of moves currently stored

public:
    // @purpose: Constructs an empty MoveList with zero moves.
    MoveList() : count(0) {}

    // @purpose: Appends a move to the list.
    //           Silently drops the move if the list is already at capacity (256).
    // @parameters: m - the Move to add
    // @return: None
    void add(Move m) {
        if (count < 256) {
            moves[count++] = m;
        }
    }

    // @purpose: Returns the number of moves currently in the list.
    // @return: int - move count
    int size() const { return count; }

    // @purpose: Returns true if the list contains no moves.
    // @return: bool - true when count == 0
    bool empty() const { return count == 0; }

    // Range-based for-loop support (begin/end iterators)
    Move* begin() { return moves; }
    Move* end()   { return moves + count; }
    const Move* begin() const { return moves; }
    const Move* end()   const { return moves + count; }

    // @purpose: Provides index-based access to a move.
    // @parameters: index - position in the list (0-based, unchecked)
    // @return: Reference to the Move at that position
    Move& operator[](int index)             { return moves[index]; }
    const Move& operator[](int index) const { return moves[index]; }
};

// -------------------------------------------------------------------------
// StateInfo: captures all board state that changes with a move and must be
// saved before makeMove() and restored by undoMove().
//
// Fields:
//   castlingRights - 4-bit mask: bit0=WK-side, bit1=WQ-side, bit2=BK-side, bit3=BQ-side
//   epSquare       - en passant target square; INVALID when no en passant is possible
//   fiftyMoveRule  - halfmove clock counting plies since last pawn move or capture
//   capturedPiece  - type of piece captured this move; NUM_PIECES if no capture
//   zobristKey     - Zobrist hash of the board state at this point (for repetition detection)
// -------------------------------------------------------------------------
struct StateInfo {
    uint8_t    castlingRights;   // Bits: 1=WK, 2=WQ, 4=BK, 8=BQ
    Squares    epSquare;         // En passant target square; INVALID if none
    int        fiftyMoveRule;    // Halfmove clock (reset on pawn moves and captures)
    PieceTypes capturedPiece;    // Type of piece captured; NUM_PIECES if no capture
    uint64_t   zobristKey;       // Zobrist hash used for 3-fold repetition detection
};
