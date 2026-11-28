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

// Zobrist initialization function removed if unreferenced, or call Zobrist::init() in main/board

}
