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

    /**
     * @brief Initializes all precomputed attack tables for knights, kings, and pawns.
     * @return void
     * @note Must be called once before any attack query is made (called automatically inside Board::initializeBoard). Calling this multiple times is safe – it is guarded by a static flag.
     */
    void initAttacks() {
        // Static flag ensuring initialization happens exactly once
        static bool initialized = false;
        // Return immediately if tables are already populated
        if (initialized) return;   // Only initialize once per program run
        initialized = true;

        // ---- Knight attack table ----
        // Knights move in an L-shape: (±1, ±2) or (±2, ±1) in (rank, file) offsets
        int knightMoves[8][2] = {
            {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2},
            {1, -2},  {1, 2},  {2, -1},  {2, 1}
        };
        // Loop over all 64 board squares to compute knight attack bitboards
        for (int sq = 0; sq < 64; ++sq) {
            int r = sq / 8;   // Rank of this square (0 = top rank A8..H8)
            int f = sq % 8;   // File of this square (0 = A file)
            Bitboard bm = 0;
            // Iterate over all possible knight offset moves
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
        // Loop over all 64 board squares to compute king attack bitboards
        for (int sq = 0; sq < 64; ++sq) {
            int r = sq / 8;
            int f = sq % 8;
            Bitboard bm = 0;
            // Iterate over all 8 surrounding king directions
            for (auto& m : kingMoves) {
                int nr = r + m[0];
                int nf = f + m[1];
                // Check if target square is within board boundaries
                if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                    bm |= (1ULL << (nr * 8 + nf));
                }
            }
            kingAttacks[sq] = bm;
        }

        // ---- Pawn attack table ----
        // White pawns attack diagonally toward lower rank indices (upward on board)
        // Black pawns attack diagonally toward higher rank indices (downward on board)
        // Loop over all 64 squares to populate directional pawn attack bitboards for both colors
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

    /**
     * @brief Returns the precomputed knight attack bitboard for a given square.
     * @param square Source square index (0 = A8, 63 = H1)
     * @return Bitboard with bits set for every square the knight attacks
     * @note A knight on 'square' attacks all squares reachable by an L-shaped jump.
     */
    Bitboard getKnightAttacks(int square) {
        // Return precomputed knight attack bitboard from static table
        return knightAttacks[square];
    }

    /**
     * @brief Returns the precomputed king attack bitboard for a given square.
     * @param square Source square index (0 = A8, 63 = H1)
     * @return Bitboard with bits set for every square the king attacks
     * @note A king on 'square' attacks all adjacent squares (1 step in any direction).
     */
    Bitboard getKingAttacks(int square) {
        // Return precomputed king attack bitboard from static table
        return kingAttacks[square];
    }

    /**
     * @brief Returns the precomputed pawn attack bitboard for a given square and color.
     * @param color WHITE or BLACK, determines attack direction
     * @param square Source square index (0 = A8, 63 = H1)
     * @return Bitboard with bits set for every square this pawn color attacks from 'square'
     * @note Pawns attack diagonally forward relative to their color. White attacks upward (lower rank index); Black attacks downward. This returns ATTACK squares, not push squares.
     */
    Bitboard getPawnAttacks(Colors color, int square) {
        // Return precomputed pawn attack bitboard for specified color and square
        return pawnAttacks[color][square];
    }

    /**
     * @brief Computes bishop attack squares from 'square' given the current board occupancy.
     * @param square Source square index (0 = A8, 63 = H1)
     * @param occupancy Bitboard of all occupied squares (both colors)
     * @return Bitboard with bits set for every square the bishop attacks/controls
     * @note Uses classical ray-casting along all four diagonal directions, stopping at the first occupied square encountered in each ray (blocker is included).
     */
    Bitboard getBishopAttacks(int square, Bitboard occupancy) {
        Bitboard attacks = 0;
        int r = square / 8;
        int f = square % 8;

        // Ray: Up-Left (rank decreases, file decreases)
        for (int nr = r - 1, nf = f - 1; nr >= 0 && nf >= 0; --nr, --nf) {
            int sq = nr * 8 + nf;
            attacks |= (1ULL << sq);   // Include square in attack set
            if ((occupancy & (1ULL << sq)) != 0) break;   // Blocked; include blocker square and terminate ray
        }
        // Ray: Up-Right (rank decreases, file increases)
        for (int nr = r - 1, nf = f + 1; nr >= 0 && nf < 8; --nr, ++nf) {
            int sq = nr * 8 + nf;
            attacks |= (1ULL << sq);   // Include square in attack set
            if ((occupancy & (1ULL << sq)) != 0) break;   // Blocked; include blocker square and terminate ray
        }
        // Ray: Down-Left (rank increases, file decreases)
        for (int nr = r + 1, nf = f - 1; nr < 8 && nf >= 0; ++nr, --nf) {
            int sq = nr * 8 + nf;
            attacks |= (1ULL << sq);   // Include square in attack set
            if ((occupancy & (1ULL << sq)) != 0) break;   // Blocked; include blocker square and terminate ray
        }
        // Ray: Down-Right (rank increases, file increases)
        for (int nr = r + 1, nf = f + 1; nr < 8 && nf < 8; ++nr, ++nf) {
            int sq = nr * 8 + nf;
            attacks |= (1ULL << sq);   // Include square in attack set
            if ((occupancy & (1ULL << sq)) != 0) break;   // Blocked; include blocker square and terminate ray
        }
        return attacks;
    }

    /**
     * @brief Computes rook attack squares from 'square' given the current board occupancy.
     * @param square Source square index (0 = A8, 63 = H1)
     * @param occupancy Bitboard of all occupied squares (both colors)
     * @return Bitboard with bits set for every square the rook attacks/controls
     * @note Uses classical ray-casting along all four orthogonal directions, stopping at the first occupied square encountered in each ray (blocker is included).
     */
    Bitboard getRookAttacks(int square, Bitboard occupancy) {
        Bitboard attacks = 0;
        int r = square / 8;
        int f = square % 8;

        // Ray: Up (rank decreases)
        for (int nr = r - 1; nr >= 0; --nr) {
            int sq = nr * 8 + f;
            attacks |= (1ULL << sq);   // Include square in attack set
            if ((occupancy & (1ULL << sq)) != 0) break;   // Blocked; include blocker square and terminate ray
        }
        // Ray: Down (rank increases)
        for (int nr = r + 1; nr < 8; ++nr) {
            int sq = nr * 8 + f;
            attacks |= (1ULL << sq);   // Include square in attack set
            if ((occupancy & (1ULL << sq)) != 0) break;   // Blocked; include blocker square and terminate ray
        }
        // Ray: Left (file decreases)
        for (int nf = f - 1; nf >= 0; --nf) {
            int sq = r * 8 + nf;
            attacks |= (1ULL << sq);   // Include square in attack set
            if ((occupancy & (1ULL << sq)) != 0) break;   // Blocked; include blocker square and terminate ray
        }
        // Ray: Right (file increases)
        for (int nf = f + 1; nf < 8; ++nf) {
            int sq = r * 8 + nf;
            attacks |= (1ULL << sq);   // Include square in attack set
            if ((occupancy & (1ULL << sq)) != 0) break;   // Blocked; include blocker square and terminate ray
        }
        return attacks;
    }

    /**
     * @brief Computes queen attack squares as the union of bishop and rook attacks.
     * @param square Source square index (0 = A8, 63 = H1)
     * @param occupancy Bitboard of all occupied squares (both colors)
     * @return Bitboard with bits set for every square the queen attacks/controls
     * @note Equivalent to calling getBishopAttacks | getRookAttacks on the same square.
     */
    Bitboard getQueenAttacks(int square, Bitboard occupancy) {
        // Return bitwise union of bishop and rook attacks for the given square and occupancy
        return getBishopAttacks(square, occupancy) | getRookAttacks(square, occupancy);
    }

} // namespace Attacks
