//-------------------------------------------------------
//
// File: Zobrist.h
// Author: Edward Koch
// Description: Declares the Zobrist namespace, which holds the random keys
//              used to incrementally compute and update the Zobrist hash of
//              a chess board position.
//
//              A Zobrist hash is a 64-bit value that uniquely (probabilistically)
//              identifies a board position. It is computed by XOR-ing together
//              a random 64-bit key for each piece on each square, plus keys
//              for the side to move, castling rights, and en passant file.
//
//              Incremental updates (make/undo move) XOR only the changed keys
//              rather than recomputing the entire hash, making it very fast.
//
//              The hash is primarily used by the TranspositionTable to detect
//              previously-searched positions and by the Board to detect
//              three-fold repetition draws.
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    (orig)    Initial declaration of Zobrist keys
//-------------------------------------------------------
#include <cstdint>
#include <random>

namespace Zobrist
{
    // Piece keys: pieceKeys[color][pieceType][square]
    // XOR this key when a piece of given color and type is placed on or removed from 'square'.
    static uint64_t pieceKeys[2][6][64];

    // Side-to-move key: XOR this when switching the active player (after every move).
    static uint64_t sideToMoveKey;

    // Castling rights keys: castlingKeys[rights] where rights is a 4-bit mask (0–15).
    // The full 4-bit castling state is used as an index to minimize incremental updates.
    static uint64_t castlingKeys[16];   // 4 bits for all castling combinations

    // En passant file keys: enPassantKeys[file] where file is 0–7 (A–H).
    // XOR this when an en passant target square becomes available on a given file.
    static uint64_t enPassantKeys[8];

    // Guards against double-initialization of the random key tables.
    static bool initialized = false;

    // Note: Call Zobrist::init() during board initialization (e.g., in Board's constructor)
    // to populate all keys with pseudo-random values before any hash is computed.

} // namespace Zobrist
