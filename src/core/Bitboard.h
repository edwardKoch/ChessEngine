#pragma once
#include <cstdint>
#include <string>
#include "core/ChessTypes.h"

using Bitboard = uint64_t;

namespace BitboardUtils {
    // Bit manipulation intrinsics (GCC/Clang/MSVC)
    inline int countSetBits(Bitboard bb) {
#if defined(_MSC_VER)
        return (int)__popcnt64(bb);
#else
        return __builtin_popcountll(bb);
#endif
    }

    inline int getLSB(Bitboard bb) {
#if defined(_MSC_VER)
        unsigned long index;
        _BitScanForward64(&index, bb);
        return (int)index;
#else
        return __builtin_ctzll(bb);
#endif
    }

    inline int popLSB(Bitboard& bb) {
        int idx = getLSB(bb);
        bb &= bb - 1;
        return idx;
    }

    std::string toString(Bitboard bb);
}
