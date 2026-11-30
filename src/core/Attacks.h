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

    // @purpose: Initializes all precomputed attack tables for knights, kings,
    //           and pawns. Must be called once before any attack query is made
    //           (called automatically inside Board::initializeBoard).
    //           Calling this multiple times is safe – it is guarded by a static flag.
    // @parameters: None
    // @return: None
    void initAttacks();

    // @purpose: Returns the precomputed knight attack bitboard for a given square.
    //           A knight on 'square' attacks all squares reachable by an L-shaped jump.
    // @parameters: square - source square index (0 = A8, 63 = H1)
    // @return: Bitboard with bits set for every square the knight attacks
    Bitboard getKnightAttacks(int square);

    // @purpose: Returns the precomputed king attack bitboard for a given square.
    //           A king on 'square' attacks all adjacent squares (1 step in any direction).
    // @parameters: square - source square index (0 = A8, 63 = H1)
    // @return: Bitboard with bits set for every square the king attacks
    Bitboard getKingAttacks(int square);

    // @purpose: Returns the precomputed pawn attack bitboard for a given square and color.
    //           Pawns attack diagonally forward relative to their color.
    //           White attacks upward (lower rank index); Black attacks downward.
    //           Note: this returns ATTACK squares, not push squares.
    // @parameters: color  - WHITE or BLACK, determines attack direction
    //              square - source square index (0 = A8, 63 = H1)
    // @return: Bitboard with bits set for every square this pawn color attacks from 'square'
    Bitboard getPawnAttacks(Colors color, int square);

    // @purpose: Computes bishop attack squares from 'square' given the current board occupancy.
    //           Uses classical ray-casting along all four diagonal directions, stopping
    //           at the first occupied square encountered in each ray (blocker is included).
    // @parameters: square    - source square index (0 = A8, 63 = H1)
    //              occupancy - bitboard of all occupied squares (both colors)
    // @return: Bitboard with bits set for every square the bishop attacks/controls
    Bitboard getBishopAttacks(int square, Bitboard occupancy);

    // @purpose: Computes rook attack squares from 'square' given the current board occupancy.
    //           Uses classical ray-casting along all four orthogonal directions, stopping
    //           at the first occupied square encountered in each ray (blocker is included).
    // @parameters: square    - source square index (0 = A8, 63 = H1)
    //              occupancy - bitboard of all occupied squares (both colors)
    // @return: Bitboard with bits set for every square the rook attacks/controls
    Bitboard getRookAttacks(int square, Bitboard occupancy);

    // @purpose: Computes queen attack squares as the union of bishop and rook attacks.
    //           Equivalent to calling getBishopAttacks | getRookAttacks on the same square.
    // @parameters: square    - source square index (0 = A8, 63 = H1)
    //              occupancy - bitboard of all occupied squares (both colors)
    // @return: Bitboard with bits set for every square the queen attacks/controls
    Bitboard getQueenAttacks(int square, Bitboard occupancy);

} // namespace Attacks
