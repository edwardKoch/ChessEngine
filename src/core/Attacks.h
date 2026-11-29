#pragma once
#include "core/Bitboard.h"
#include "core/ChessTypes.h"

namespace Attacks {
    void initAttacks();

    Bitboard getKnightAttacks(int square);
    Bitboard getKingAttacks(int square);
    Bitboard getPawnAttacks(Colors color, int square);
    Bitboard getBishopAttacks(int square, Bitboard occupancy);
    Bitboard getRookAttacks(int square, Bitboard occupancy);
    Bitboard getQueenAttacks(int square, Bitboard occupancy);
}
