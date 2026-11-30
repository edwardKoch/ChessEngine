//-------------------------------------------------------
//
// File: Bitboard.h
// Author: Edward Koch
// Description: Defines the Bitboard type (uint64_t) used to represent
//              chess board state as a 64-bit integer where each bit
//              corresponds to one square (bit 0 = A8, bit 63 = H1).
//              Also provides utility functions for common bit operations
//              used throughout the move generator and evaluator.
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    (orig)    Initial Creation of Bitboard utilities
//-------------------------------------------------------
#pragma once
#include <cstdint>
#include <string>
#include "core/ChessTypes.h"

// A Bitboard is a 64-bit integer representing the chess board.
// Bit layout: bit 0 = A8 (top-left), bit 63 = H1 (bottom-right),
// advancing left-to-right, then top-to-bottom through the board.
using Bitboard = uint64_t;

namespace BitboardUtils {

    // @purpose: Returns the number of set bits (1s) in a bitboard.
    //           Used to count pieces, mobility, etc.
    // @parameters: bb - the bitboard to count
    // @return: int - population count (number of bits set to 1)
    inline int countSetBits(Bitboard bb) {
#if defined(_MSC_VER)
        // MSVC intrinsic for 64-bit population count
        return (int)__popcnt64(bb);
#else
        // GCC/Clang built-in for 64-bit population count
        return __builtin_popcountll(bb);
#endif
    }

    // @purpose: Returns the index of the least significant bit (LSB) that is set.
    //           Equivalent to finding the lowest-indexed occupied square.
    //           Undefined behaviour if bb == 0.
    // @parameters: bb - a non-zero bitboard
    // @return: int - index (0-63) of the lowest set bit
    inline int getLSB(Bitboard bb) {
#if defined(_MSC_VER)
        // MSVC: _BitScanForward64 stores the bit index in 'index'
        unsigned long index;
        _BitScanForward64(&index, bb);
        return (int)index;
#else
        // GCC/Clang: count trailing zeros to find the LSB position
        return __builtin_ctzll(bb);
#endif
    }

    // @purpose: Returns the index of the least significant set bit and
    //           simultaneously clears that bit from the bitboard.
    //           Used to iterate over all set squares in a bitboard efficiently:
    //             while (bb) { int sq = popLSB(bb); /* process sq */ }
    // @parameters: bb - reference to a non-zero bitboard; modified in place
    // @return: int - index (0-63) of the LSB before it was cleared
    inline int popLSB(Bitboard& bb) {
        int idx = getLSB(bb);
        bb &= bb - 1;   // Clear the lowest set bit (standard bit-trick)
        return idx;
    }

    // @purpose: Converts a bitboard to a human-readable 8x8 grid string
    //           suitable for console debugging. Set squares are shown as 'X'.
    // @parameters: bb - the bitboard to visualize
    // @return: std::string - multi-line grid representation of the bitboard
    std::string toString(Bitboard bb);

} // namespace BitboardUtils
