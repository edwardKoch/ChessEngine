#include "Attacks.h"

namespace Attacks {
    static Bitboard knightAttacks[64];
    static Bitboard kingAttacks[64];
    static Bitboard pawnAttacks[2][64];

    void initAttacks() {
        static bool initialized = false;
        if (initialized) return;
        initialized = true;

        // Knight attacks
        int knightMoves[8][2] = {
            {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
            {1, -2}, {1, 2}, {2, -1}, {2, 1}
        };
        for (int sq = 0; sq < 64; ++sq) {
            int r = sq / 8;
            int f = sq % 8;
            Bitboard bm = 0;
            for (auto& m : knightMoves) {
                int nr = r + m[0];
                int nf = f + m[1];
                if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                    bm |= (1ULL << (nr * 8 + nf));
                }
            }
            knightAttacks[sq] = bm;
        }

        // King attacks
        int kingMoves[8][2] = {
            {-1, -1}, {-1, 0}, {-1, 1},
            {0, -1},           {0, 1},
            {1, -1},  {1, 0},  {1, 1}
        };
        for (int sq = 0; sq < 64; ++sq) {
            int r = sq / 8;
            int f = sq % 8;
            Bitboard bm = 0;
            for (auto& m : kingMoves) {
                int nr = r + m[0];
                int nf = f + m[1];
                if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                    bm |= (1ULL << (nr * 8 + nf));
                }
            }
            kingAttacks[sq] = bm;
        }

        // Pawn attacks
        for (int sq = 0; sq < 64; ++sq) {
            int r = sq / 8;
            int f = sq % 8;
            // White pawns move up (rank - 1)
            Bitboard wAttacks = 0;
            if (r > 0) {
                if (f > 0) wAttacks |= (1ULL << ((r - 1) * 8 + (f - 1)));
                if (f < 7) wAttacks |= (1ULL << ((r - 1) * 8 + (f + 1)));
            }
            pawnAttacks[WHITE][sq] = wAttacks;

            // Black pawns move down (rank + 1)
            Bitboard bAttacks = 0;
            if (r < 7) {
                if (f > 0) bAttacks |= (1ULL << ((r + 1) * 8 + (f - 1)));
                if (f < 7) bAttacks |= (1ULL << ((r + 1) * 8 + (f + 1)));
            }
            pawnAttacks[BLACK][sq] = bAttacks;
        }
    }

    Bitboard getKnightAttacks(int square) {
        return knightAttacks[square];
    }

    Bitboard getKingAttacks(int square) {
        return kingAttacks[square];
    }

    Bitboard getPawnAttacks(Colors color, int square) {
        return pawnAttacks[color][square];
    }

    Bitboard getBishopAttacks(int square, Bitboard occupancy) {
        Bitboard attacks = 0;
        int r = square / 8;
        int f = square % 8;

        // Up-Left
        for (int nr = r - 1, nf = f - 1; nr >= 0 && nf >= 0; --nr, --nf) {
            int sq = nr * 8 + nf;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        // Up-Right
        for (int nr = r - 1, nf = f + 1; nr >= 0 && nf < 8; --nr, ++nf) {
            int sq = nr * 8 + nf;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        // Down-Left
        for (int nr = r + 1, nf = f - 1; nr < 8 && nf >= 0; ++nr, --nf) {
            int sq = nr * 8 + nf;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        // Down-Right
        for (int nr = r + 1, nf = f + 1; nr < 8 && nf < 8; ++nr, ++nf) {
            int sq = nr * 8 + nf;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        return attacks;
    }

    Bitboard getRookAttacks(int square, Bitboard occupancy) {
        Bitboard attacks = 0;
        int r = square / 8;
        int f = square % 8;

        // Up
        for (int nr = r - 1; nr >= 0; --nr) {
            int sq = nr * 8 + f;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        // Down
        for (int nr = r + 1; nr < 8; ++nr) {
            int sq = nr * 8 + f;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        // Left
        for (int nf = f - 1; nf >= 0; --nf) {
            int sq = r * 8 + nf;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        // Right
        for (int nf = f + 1; nf < 8; ++nf) {
            int sq = r * 8 + nf;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        return attacks;
    }

    Bitboard getQueenAttacks(int square, Bitboard occupancy) {
        return getBishopAttacks(square, occupancy) | getRookAttacks(square, occupancy);
    }
}
