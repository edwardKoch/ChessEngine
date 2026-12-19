/**
 * @file Zobrist.h
 * @author Edward Koch
 * @brief Declares the Zobrist namespace holding C++17 inline 64-bit random keys and SplitMix64 initialization.
 *
 * Call Zobrist::init() during board initialization to populate all keys before computing hashes.
 *
 * Revision History:
 * - E. Koch | (orig) | Initial declaration of Zobrist keys
 * - E. Koch | (C++17) | Converted static members to inline with deterministic SplitMix64 PRNG init
 */

#pragma once

#include <cstdint>

namespace Zobrist
{
    /**
     * @brief Piece keys: pieceKeys[color][pieceType][square]
     *        XOR this key when a piece of given color and type is placed on or removed from 'square'.
     */
    inline uint64_t pieceKeys[2][6][64];

    /**
     * @brief Side-to-move key: XOR this when switching the active player (after every move).
     */
    inline uint64_t sideToMoveKey;

    /**
     * @brief Castling rights keys: castlingKeys[rights] where rights is a 4-bit mask (0–15).
     *        The full 4-bit castling state is used as an index to minimize incremental updates.
     */
    inline uint64_t castlingKeys[16];   // 4 bits for all castling combinations

    /**
     * @brief En passant file keys: enPassantKeys[file] where file is 0–7 (A–H).
     *        XOR this when an en passant target square becomes available on a given file.
     */
    inline uint64_t enPassantKeys[8];

    /**
     * @brief Guards against double-initialization of the random key tables.
     */
    inline bool initialized = false;

    /**
     * @brief Initializes all Zobrist key tables deterministically using SplitMix64 PRNG.
     */
    inline void init()
    {
        if (initialized) return;

        uint64_t seed = 0x123456789ABCDEF0ULL;
        auto nextRandom = [&seed]() {
            seed ^= seed >> 12;
            seed ^= seed << 25;
            seed ^= seed >> 27;
            return seed * 0x2545F4914F6CDD1DULL;
        };

        for (int c = 0; c < 2; ++c)
        {
            for (int p = 0; p < 6; ++p)
            {
                for (int sq = 0; sq < 64; ++sq)
                {
                    pieceKeys[c][p][sq] = nextRandom();
                }
            }
        }

        sideToMoveKey = nextRandom();

        for (int i = 0; i < 16; ++i)
        {
            castlingKeys[i] = nextRandom();
        }

        for (int i = 0; i < 8; ++i)
        {
            enPassantKeys[i] = nextRandom();
        }

        initialized = true;
    }

} // namespace Zobrist

