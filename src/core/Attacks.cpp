//-------------------------------------------------------
//
// File: Attacks.cpp
// Author: Edward Koch
// Description: Implements attack table initialization and all piece-attack
//              query functions declared in Attacks.h.
//
//              Non-sliding attacks (knight, king, pawn) are precomputed into
//              static lookup tables during initAttacks() so that queries are O(1).
//
//              Sliding attacks (bishop, rook, queen) are computed on-the-fly
//              using classical ray-casting with occupancy masking. Each ray
//              extends until it hits the board edge or an occupied square.
//              The first blocker in each ray IS included (represents a capture).
//
//              All square indices use the layout: 0 = A8 (top-left), 63 = H1
//              (bottom-right), advancing file-first then rank-first.
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    (orig)    Initial Creation of Attacks module
//-------------------------------------------------------
#include "Attacks.h"

namespace Attacks {

    // --- Module-private static attack tables ---

    // Precomputed knight attacks: knightAttacks[sq] = all squares a knight on sq attacks
    static Bitboard knightAttacks[64];

    // Precomputed king attacks: kingAttacks[sq] = all squares a king on sq attacks
    static Bitboard kingAttacks[64];

    // Precomputed pawn attacks: pawnAttacks[color][sq] = squares pawn of 'color' on sq attacks
    static Bitboard pawnAttacks[2][64];

    // -------------------------------------------------------------------------
    // @purpose: Populates knightAttacks, kingAttacks, and pawnAttacks tables.
    //           Uses an offset-based approach: for each square, iterate over the
    //           legal (rank, file) offsets for each piece type and set the
    //           corresponding bit if the resulting square stays on the board.
    //           Safe to call multiple times; guarded by a static initialization flag.
    // @parameters: None
    // @return: None
    // -------------------------------------------------------------------------
    void initAttacks() {
        static bool initialized = false;
        if (initialized) return;   // Only initialize once per program run
        initialized = true;

        // ---- Knight attack table ----
        // Knights move in an L-shape: (±1, ±2) or (±2, ±1) in (rank, file) offsets
        int knightMoves[8][2] = {
            {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
            {1, -2},  {1, 2},  {2, -1},  {2, 1}
        };
        for (int sq = 0; sq < 64; ++sq) {
            int r = sq / 8;   // Rank of this square (0 = top rank A8..H8)
            int f = sq % 8;   // File of this square (0 = A file)
            Bitboard bm = 0;
            for (auto& m : knightMoves) {
                int nr = r + m[0];
                int nf = f + m[1];
                // Only add the square if it stays within the 8x8 board bounds
                if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                    bm |= (1ULL << (nr * 8 + nf));
                }
            }
            knightAttacks[sq] = bm;
        }

        // ---- King attack table ----
        // Kings move one step in any of the 8 surrounding squares
        int kingMoves[8][2] = {
            {-1, -1}, {-1, 0}, {-1, 1},
            {0, -1},            {0, 1},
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

        // ---- Pawn attack table ----
        // White pawns attack diagonally toward lower rank indices (upward on board)
        // Black pawns attack diagonally toward higher rank indices (downward on board)
        for (int sq = 0; sq < 64; ++sq) {
            int r = sq / 8;
            int f = sq % 8;

            // White pawn: attacks squares diagonally forward (rank - 1)
            Bitboard wAttacks = 0;
            if (r > 0) {
                if (f > 0) wAttacks |= (1ULL << ((r - 1) * 8 + (f - 1)));   // Diagonal left
                if (f < 7) wAttacks |= (1ULL << ((r - 1) * 8 + (f + 1)));   // Diagonal right
            }
            pawnAttacks[WHITE][sq] = wAttacks;

            // Black pawn: attacks squares diagonally forward (rank + 1)
            Bitboard bAttacks = 0;
            if (r < 7) {
                if (f > 0) bAttacks |= (1ULL << ((r + 1) * 8 + (f - 1)));   // Diagonal left
                if (f < 7) bAttacks |= (1ULL << ((r + 1) * 8 + (f + 1)));   // Diagonal right
            }
            pawnAttacks[BLACK][sq] = bAttacks;
        }
    }

    // -------------------------------------------------------------------------
    // @purpose: Returns the precomputed knight attack bitboard for 'square'.
    // @parameters: square - source square index (0–63)
    // @return: Bitboard of all squares attacked by a knight on 'square'
    // -------------------------------------------------------------------------
    Bitboard getKnightAttacks(int square) {
        return knightAttacks[square];
    }

    // -------------------------------------------------------------------------
    // @purpose: Returns the precomputed king attack bitboard for 'square'.
    // @parameters: square - source square index (0–63)
    // @return: Bitboard of all squares attacked by a king on 'square'
    // -------------------------------------------------------------------------
    Bitboard getKingAttacks(int square) {
        return kingAttacks[square];
    }

    // -------------------------------------------------------------------------
    // @purpose: Returns the precomputed pawn attack bitboard for 'square' and 'color'.
    // @parameters: color  - WHITE or BLACK
    //              square - source square index (0–63)
    // @return: Bitboard of all squares attacked by a pawn of 'color' on 'square'
    // -------------------------------------------------------------------------
    Bitboard getPawnAttacks(Colors color, int square) {
        return pawnAttacks[color][square];
    }

    // -------------------------------------------------------------------------
    // @purpose: Computes bishop attacks from 'square' using ray-casting along
    //           the four diagonal directions (up-left, up-right, down-left, down-right).
    //           Each ray extends until the board edge or an occupied square.
    //           The blocker square itself is included (represents a capture target).
    // @parameters: square    - source square index (0–63)
    //              occupancy - bitboard of all occupied squares (both colors)
    // @return: Bitboard of all squares the bishop attacks from 'square'
    // -------------------------------------------------------------------------
    Bitboard getBishopAttacks(int square, Bitboard occupancy) {
        Bitboard attacks = 0;
        int r = square / 8;
        int f = square % 8;

        // Ray: Up-Left (rank decreases, file decreases)
        for (int nr = r - 1, nf = f - 1; nr >= 0 && nf >= 0; --nr, --nf) {
            int sq = nr * 8 + nf;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;   // Blocked; include blocker square
        }
        // Ray: Up-Right (rank decreases, file increases)
        for (int nr = r - 1, nf = f + 1; nr >= 0 && nf < 8; --nr, ++nf) {
            int sq = nr * 8 + nf;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        // Ray: Down-Left (rank increases, file decreases)
        for (int nr = r + 1, nf = f - 1; nr < 8 && nf >= 0; ++nr, --nf) {
            int sq = nr * 8 + nf;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        // Ray: Down-Right (rank increases, file increases)
        for (int nr = r + 1, nf = f + 1; nr < 8 && nf < 8; ++nr, ++nf) {
            int sq = nr * 8 + nf;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        return attacks;
    }

    // -------------------------------------------------------------------------
    // @purpose: Computes rook attacks from 'square' using ray-casting along
    //           the four orthogonal directions (up, down, left, right).
    //           Each ray extends until the board edge or an occupied square.
    //           The blocker square itself is included (represents a capture target).
    // @parameters: square    - source square index (0–63)
    //              occupancy - bitboard of all occupied squares (both colors)
    // @return: Bitboard of all squares the rook attacks from 'square'
    // -------------------------------------------------------------------------
    Bitboard getRookAttacks(int square, Bitboard occupancy) {
        Bitboard attacks = 0;
        int r = square / 8;
        int f = square % 8;

        // Ray: Up (rank decreases)
        for (int nr = r - 1; nr >= 0; --nr) {
            int sq = nr * 8 + f;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;   // Blocked; include blocker square
        }
        // Ray: Down (rank increases)
        for (int nr = r + 1; nr < 8; ++nr) {
            int sq = nr * 8 + f;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        // Ray: Left (file decreases)
        for (int nf = f - 1; nf >= 0; --nf) {
            int sq = r * 8 + nf;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        // Ray: Right (file increases)
        for (int nf = f + 1; nf < 8; ++nf) {
            int sq = r * 8 + nf;
            attacks |= (1ULL << sq);
            if ((occupancy & (1ULL << sq)) != 0) break;
        }
        return attacks;
    }

    // -------------------------------------------------------------------------
    // @purpose: Computes queen attacks as the bitwise union of bishop and rook attacks.
    //           A queen's reach is the combination of diagonal and orthogonal rays.
    // @parameters: square    - source square index (0–63)
    //              occupancy - bitboard of all occupied squares (both colors)
    // @return: Bitboard of all squares the queen attacks from 'square'
    // -------------------------------------------------------------------------
    Bitboard getQueenAttacks(int square, Bitboard occupancy) {
        return getBishopAttacks(square, occupancy) | getRookAttacks(square, occupancy);
    }

} // namespace Attacks
