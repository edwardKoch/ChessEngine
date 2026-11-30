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

    /**
     * @brief Counts the number of set bits (1s) in a 64-bit bitboard.
     * @param bb The 64-bit bitboard to count set bits in.
     * @return int The number of set bits (population count) in the bitboard.
     * @note Uses hardware intrinsic (__popcnt64 on MSVC, __builtin_popcountll on GCC/Clang) for high performance.
     */
    inline int countSetBits(Bitboard bb) {
#if defined(_MSC_VER)
        // MSVC hardware intrinsic for 64-bit population count
        return (int)__popcnt64(bb);
#else
        // GCC/Clang built-in for 64-bit population count
        return __builtin_popcountll(bb);
#endif
    }

    /**
     * @brief Returns the 0-indexed position of the least significant set bit (LSB) in a 64-bit bitboard.
     * @param bb A non-zero 64-bit bitboard.
     * @return int Index (0-63) of the lowest set bit.
     * @warning Precondition: bb must be non-zero (bb != 0). Passing 0 results in undefined behavior.
     */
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

    /**
     * @brief Retrieves the index of the least significant set bit (LSB) and clears it from the bitboard.
     * @param bb Reference to a non-zero 64-bit bitboard, modified in-place by clearing its LSB.
     * @return int Index (0-63) of the LSB prior to being cleared.
     * @note Mutates the passed bitboard reference by clearing the LSB via bb &= bb - 1. Precondition: bb != 0.
     */
    inline int popLSB(Bitboard& bb) {
        // Retrieve the least significant set bit index
        int idx = getLSB(bb);
        // Clear the lowest set bit using standard bitwise AND subtraction trick
        bb &= bb - 1;
        return idx;
    }

    /**
     * @brief Converts a 64-bit bitboard into a formatted 8x8 ASCII string representation for debugging.
     * @param bb The 64-bit bitboard to render.
     * @return std::string Multi-line string showing an 8x8 grid with 'X' for set bits and spaces for clear bits.
     * @note Renders ranks 8 to 1 and files A to H with borders, helpful for visual console inspection.
     */
    std::string toString(Bitboard bb);

} // namespace BitboardUtils
