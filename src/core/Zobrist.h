#include <cstdint>
#include <random>

namespace Zobrist
{
    // Zobrist keys for pieces (64 squares * 2 colors * 6 types)
    // plus turn, castling rights (4), en passant (8 files)
    static uint64_t pieceKeys[2][6][64];
    static uint64_t sideToMoveKey;
    static uint64_t castlingKeys[16]; // 4 bits for castling
    static uint64_t enPassantKeys[8];

    static bool initialized = false;

    static void init()
    {
        if (initialized) return;

        std::mt19937_64 generator(42); // Fixed seed for deterministic hashing
        std::uniform_int_distribution<uint64_t> distribution;

        for (int color = 0; color < 2; ++color)
        {
            for (int piece = 0; piece < 6; ++piece)
            {
                for (int sq = 0; sq < 64; ++sq)
                {
                    pieceKeys[color][piece][sq] = distribution(generator);
                }
            }
        }

        sideToMoveKey = distribution(generator);

        for (int i = 0; i < 16; ++i)
        {
            castlingKeys[i] = distribution(generator);
        }

        for (int i = 0; i < 8; ++i)
        {
            enPassantKeys[i] = distribution(generator);
        }

        initialized = true;
    }
}
