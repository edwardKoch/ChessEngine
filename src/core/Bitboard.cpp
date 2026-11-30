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

    /**
     * @brief Converts a 64-bit bitboard into a formatted 8x8 ASCII string representation for debugging.
     * @param bb The 64-bit bitboard to render.
     * @return std::string Multi-line string showing an 8x8 grid with 'X' for set bits and spaces for clear bits.
     * @note Renders ranks 8 to 1 and files A to H with borders, helpful for visual console inspection.
     */
    std::string toString(Bitboard bb) {
        std::ostringstream oss;
        // Format top grid border
        oss << "\n  +---+---+---+---+---+---+---+---+\n";
        // Iterate over ranks from 0 (top/rank 8) to 7 (bottom/rank 1)
        for (int rank = 0; rank < 8; ++rank) {
            // Write rank number label
            oss << 8 - rank << " |";
            // Iterate over files from 0 (file A) to 7 (file H)
            for (int file = 0; file < 8; ++file) {
                // Bit index: rank * 8 + file (bit 0 = A8 top-left, bit 63 = H1 bottom-right)
                int square = rank * 8 + file;
                // Test if the bit at this square position is set
                if ((bb >> square) & 1ULL) {
                    oss << " X |";   // Set bit = occupied square
                } else {
                    oss << "   |";   // Clear bit = empty square
                }
            }
            // Format horizontal rank separator line
            oss << "\n  +---+---+---+---+---+---+---+---+\n";
        }
        // Write file labels line
        oss << "    A   B   C   D   E   F   G   H\n";
        return oss.str();
    }

} // namespace BitboardUtils
