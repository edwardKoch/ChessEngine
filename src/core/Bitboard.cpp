#include "Bitboard.h"
#include <iostream>
#include <sstream>

namespace BitboardUtils {
    std::string toString(Bitboard bb) {
        std::ostringstream oss;
        oss << "\n  +---+---+---+---+---+---+---+---+\n";
        for (int rank = 0; rank < 8; ++rank) {
            oss << 8 - rank << " |";
            for (int file = 0; file < 8; ++file) {
                int square = rank * 8 + file;
                if ((bb >> square) & 1ULL) {
                    oss << " X |";
                } else {
                    oss << "   |";
                }
            }
            oss << "\n  +---+---+---+---+---+---+---+---+\n";
        }
        oss << "    A   B   C   D   E   F   G   H\n";
        return oss.str();
    }
}
