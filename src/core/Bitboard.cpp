//-------------------------------------------------------
//
// File: Bitboard.cpp
// Author: Edward Koch
// Description: Implements BitboardUtils::toString, which renders a 64-bit
//              bitboard as a human-readable 8x8 console grid for debugging.
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    (orig)    Initial Creation
//-------------------------------------------------------
#include "Bitboard.h"
#include <iostream>
#include <sstream>

namespace BitboardUtils {

    // @purpose: Converts a bitboard to a printable 8x8 grid string.
    //           Each set bit (1) is displayed as 'X'; clear bits (0) as spaces.
    //           Useful for visually verifying attack maps and piece placement.
    // @parameters: bb - the bitboard to visualize
    // @return: std::string - formatted board grid with rank numbers and file letters
    std::string toString(Bitboard bb) {
        std::ostringstream oss;
        oss << "\n  +---+---+---+---+---+---+---+---+\n";
        for (int rank = 0; rank < 8; ++rank) {
            oss << 8 - rank << " |";
            for (int file = 0; file < 8; ++file) {
                // Bit index: rank * 8 + file (bit 0 = A8 top-left, bit 63 = H1 bottom-right)
                int square = rank * 8 + file;
                if ((bb >> square) & 1ULL) {
                    oss << " X |";   // Set bit = occupied square
                } else {
                    oss << "   |";   // Clear bit = empty square
                }
            }
            oss << "\n  +---+---+---+---+---+---+---+---+\n";
        }
        oss << "    A   B   C   D   E   F   G   H\n";
        return oss.str();
    }

} // namespace BitboardUtils
