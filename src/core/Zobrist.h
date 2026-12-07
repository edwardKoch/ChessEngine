/**
 * @file Zobrist.h
 * @author Edward Koch
 * @brief Declares the Zobrist namespace holding 64-bit random keys for incremental board hashing.
 *
 * Call Zobrist::init() during board initialization to populate all keys before computing hashes.
 *
 * Revision History:
 * - E. Koch | (orig) | Initial declaration of Zobrist keys
 */

#include <cstdint>
#include <random>

namespace Zobrist
{
    /**
     * @brief Piece keys: pieceKeys[color][pieceType][square]
     *        XOR this key when a piece of given color and type is placed on or removed from 'square'.
     */
    static uint64_t pieceKeys[2][6][64];

    /**
     * @brief Side-to-move key: XOR this when switching the active player (after every move).
     */
    static uint64_t sideToMoveKey;

    /**
     * @brief Castling rights keys: castlingKeys[rights] where rights is a 4-bit mask (0–15).
     *        The full 4-bit castling state is used as an index to minimize incremental updates.
     */
    static uint64_t castlingKeys[16];   // 4 bits for all castling combinations

    /**
     * @brief En passant file keys: enPassantKeys[file] where file is 0–7 (A–H).
     *        XOR this when an en passant target square becomes available on a given file.
     */
    static uint64_t enPassantKeys[8];

    /**
     * @brief Guards against double-initialization of the random key tables.
     */
    static bool initialized = false;

} // namespace Zobrist
