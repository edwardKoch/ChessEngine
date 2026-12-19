/**
 * @file TranspositionTable.h
 * @author Edward Koch
 * @brief Declares TTEntry and TranspositionTable for caching alpha-beta search results.
 *
 * Implements a 16-byte cache-aligned hash table indexed via power-of-2 bitmask with an always-replace
 * collision policy, storing key, depth, score, bound flag, and packed move.
 *
 * Revision History:
 * - E. Koch | (orig) | Initial Creation of TranspositionTable
 * - Refactored to 16-byte cache-aligned TTEntry with packed moves and mate normalization.
 */
#ifndef TRANSPOSITION_TABLE_H
#define TRANSPOSITION_TABLE_H

#include <cstdint>
#include <vector>
#include <algorithm>
#include <cctype>
#include "core/ChessTypes.h"
#include "core/Move.h"

/**
 * @brief Mate score constant for search evaluations.
 */
constexpr int MATE_SCORE = 30000;

/**
 * @brief Threshold above which scores are recognized as mate scores.
 */
constexpr int MATE_THRESHOLD = 29000;

/**
 * @brief Enum representing the bound flags used in the transposition table.
 */
enum TTFlag : uint8_t
{
    TT_NONE       = 0,
    TT_EXACT      = 1,
    TT_LOWERBOUND = 2,
    TT_UPPERBOUND = 3
};

/**
 * @brief Packs a Move object into a compact 16-bit integer for cache efficiency.
 * @param m Reference to the Move object to pack.
 * @return 16-bit packed move representation.
 */
inline uint16_t packMove(const Move& m)
{
    uint16_t start = static_cast<uint16_t>(m.start);
    uint16_t end = static_cast<uint16_t>(m.end);
    uint16_t promoCode = 0;
    if (m.targetPromotion != '\0')
    {
        char p = static_cast<char>(std::toupper(static_cast<unsigned char>(m.targetPromotion)));
        if (p == 'N') promoCode = 1;
        else if (p == 'B') promoCode = 2;
        else if (p == 'R') promoCode = 3;
        else if (p == 'Q') promoCode = 4;
    }
    return (start & 0x3F) | ((end & 0x3F) << 6) | ((promoCode & 0x7) << 12);
}

/**
 * @brief Unpacks a 16-bit integer into move endpoints and promotion metadata.
 * @param packed 16-bit packed move representation.
 * @param start Output parameter receiving the starting square.
 * @param end Output parameter receiving the ending square.
 * @param promoChar Output parameter receiving the promotion character.
 * @param sideToMove Color of the side moving.
 */
inline void unpackMove(uint16_t packed, Squares& start, Squares& end, char& promoChar, Colors sideToMove)
{
    start = static_cast<Squares>(packed & 0x3F);
    end = static_cast<Squares>((packed >> 6) & 0x3F);
    uint16_t promoCode = (packed >> 12) & 0x7;
    promoChar = '\0';
    if (promoCode > 0)
    {
        char base = 'Q';
        if (promoCode == 1) base = 'N';
        else if (promoCode == 2) base = 'B';
        else if (promoCode == 3) base = 'R';
        else if (promoCode == 4) base = 'Q';

        promoChar = (sideToMove == WHITE) ? base : static_cast<char>(std::tolower(static_cast<unsigned char>(base)));
    }
}

/**
 * @brief Represents a single 16-byte cache-aligned slot in the transposition table.
 */
struct alignas(16) TTEntry
{
    uint64_t key;       // 8 bytes: Full Zobrist hash key
    int16_t  score;     // 2 bytes: Evaluation score (mate-normalized)
    int16_t  eval;      // 2 bytes: Static evaluation score
    uint16_t move;      // 2 bytes: Packed best move
    uint8_t  depth;     // 1 byte:  Search depth
    uint8_t  flag;      // 1 byte:  TTFlag (EXACT, LOWERBOUND, UPPERBOUND)
};

static_assert(sizeof(TTEntry) == 16, "TTEntry must be exactly 16 bytes!");

/**
 * @brief Fixed-size hash table caching alpha-beta search results using power-of-2 bitmask indexing.
 */
class TranspositionTable
{
public:
    TranspositionTable(size_t size);
    ~TranspositionTable();

    void resize(size_t numEntries);
    void store(uint64_t key, int depth, int score, int eval, TTFlag flag, uint16_t move, int ply);
    bool probe(uint64_t key, int depth, int alpha, int beta, int& outScore, uint16_t& outMove, int ply) const;
    void clear();

    size_t size() const { return tableSize; }

private:
    size_t                  tableSize;
    size_t                  bitmask;
    std::vector<TTEntry>    table;
};

#endif // TRANSPOSITION_TABLE_H
