//-------------------------------------------------------
//
// File: Attacks.h
// Author: Edward Koch
// Description: Declares the Attacks namespace, which provides
//              precomputed and on-the-fly attack bitboards for all
//              piece types. These are used during both legal move
//              generation and check/attack detection.
//
//              Attack tables are initialized once via initAttacks()
//              and stored in module-level static arrays for O(1) lookup
//              of non-sliding pieces. Sliding pieces (bishop, rook, queen)
//              compute attacks on-the-fly using occupancy masking.
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    (orig)    Initial Creation of Attacks namespace
//-------------------------------------------------------
#pragma once
#include "core/Bitboard.h"
#include "core/ChessTypes.h"

namespace Attacks {

    /**
     * @brief Initializes all precomputed attack tables for knights, kings, and pawns.
     * @return void
     * @note Must be called once before any attack query is made (called automatically inside Board::initializeBoard). Calling this multiple times is safe – it is guarded by a static flag.
     */
    void initAttacks();

    /**
     * @brief Returns the precomputed knight attack bitboard for a given square.
     * @param square Source square index (0 = A8, 63 = H1)
     * @return Bitboard with bits set for every square the knight attacks
     * @note A knight on 'square' attacks all squares reachable by an L-shaped jump.
     */
    Bitboard getKnightAttacks(int square);

    /**
     * @brief Returns the precomputed king attack bitboard for a given square.
     * @param square Source square index (0 = A8, 63 = H1)
     * @return Bitboard with bits set for every square the king attacks
     * @note A king on 'square' attacks all adjacent squares (1 step in any direction).
     */
    Bitboard getKingAttacks(int square);

    /**
     * @brief Returns the precomputed pawn attack bitboard for a given square and color.
     * @param color WHITE or BLACK, determines attack direction
     * @param square Source square index (0 = A8, 63 = H1)
     * @return Bitboard with bits set for every square this pawn color attacks from 'square'
     * @note Pawns attack diagonally forward relative to their color. White attacks upward (lower rank index); Black attacks downward. This returns ATTACK squares, not push squares.
     */
    Bitboard getPawnAttacks(Colors color, int square);

    /**
     * @brief Computes bishop attack squares from 'square' given the current board occupancy.
     * @param square Source square index (0 = A8, 63 = H1)
     * @param occupancy Bitboard of all occupied squares (both colors)
     * @return Bitboard with bits set for every square the bishop attacks/controls
     * @note Uses classical ray-casting along all four diagonal directions, stopping at the first occupied square encountered in each ray (blocker is included).
     */
    Bitboard getBishopAttacks(int square, Bitboard occupancy);

    /**
     * @brief Computes rook attack squares from 'square' given the current board occupancy.
     * @param square Source square index (0 = A8, 63 = H1)
     * @param occupancy Bitboard of all occupied squares (both colors)
     * @return Bitboard with bits set for every square the rook attacks/controls
     * @note Uses classical ray-casting along all four orthogonal directions, stopping at the first occupied square encountered in each ray (blocker is included).
     */
    Bitboard getRookAttacks(int square, Bitboard occupancy);

    /**
     * @brief Computes queen attack squares as the union of bishop and rook attacks.
     * @param square Source square index (0 = A8, 63 = H1)
     * @param occupancy Bitboard of all occupied squares (both colors)
     * @return Bitboard with bits set for every square the queen attacks/controls
     * @note Equivalent to calling getBishopAttacks | getRookAttacks on the same square.
     */
    Bitboard getQueenAttacks(int square, Bitboard occupancy);

} // namespace Attacks
