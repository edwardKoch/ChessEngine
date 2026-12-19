/**
 * @file TranspositionTable.cpp
 * @author Edward Koch
 * @brief Implements the TranspositionTable class for caching alpha-beta search results.
 *
 * Revision History:
 * - E. Koch | (orig) | Initial Creation of TranspositionTable
 * - Refactored to 16-byte cache-aligned TTEntry with power-of-2 bitmask indexing and mate normalization.
 */
#include "core/TranspositionTable.h"
#include <iostream>

/**
 * @brief Helper function to round up to the nearest power of two.
 * @param n Input number.
 * @return Nearest power of two greater than or equal to n (minimum 1).
 */
static size_t roundUpToPowerOfTwo(size_t n)
{
    if (n == 0) return 1;
    --n;
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
    n |= n >> 32;
    return ++n;
}

/**
 * @brief Constructs a transposition table with the given number of slots.
 * @param size Requested number of table slots.
 */
TranspositionTable::TranspositionTable(size_t size)
{
    resize(size);
}

/**
 * @brief Destroys the TranspositionTable object.
 */
TranspositionTable::~TranspositionTable()
{
}

/**
 * @brief Resizes or initializes the transposition table to a power-of-2 size.
 * @param numEntries Requested number of table entries.
 */
void TranspositionTable::resize(size_t numEntries)
{
    tableSize = roundUpToPowerOfTwo(numEntries);
    bitmask = tableSize - 1;
    table.assign(tableSize, {0, 0, 0, 0, 0, TT_NONE});
}

/**
 * @brief Stores a position entry in the table using an always-replace policy with mate score normalization.
 * @param key Zobrist hash of the position being stored.
 * @param depth Search depth of the result.
 * @param score Evaluation score from the search.
 * @param eval Static evaluation score.
 * @param flag TTFlag bound type.
 * @param move Packed best move.
 * @param ply Current search ply from root.
 */
void TranspositionTable::store(uint64_t key, int depth, int score, int eval, TTFlag flag, uint16_t move, int ply)
{
    // Normalize mate scores relative to root ply
    int normScore = score;
    if (score > MATE_THRESHOLD)
    {
        normScore = score + ply;
    }
    else if (score < -MATE_THRESHOLD)
    {
        normScore = score - ply;
    }

    size_t index = key & bitmask;
    table[index] = {
        key,
        static_cast<int16_t>(normScore),
        static_cast<int16_t>(eval),
        move,
        static_cast<uint8_t>(std::min(depth, 255)),
        static_cast<uint8_t>(flag)
    };
}

/**
 * @brief Looks up a position in the table and retrieves its cached result if valid.
 * @param key Zobrist hash of the position to look up.
 * @param depth Minimum search depth required for the cached result to be usable.
 * @param alpha Current alpha bound of the alpha-beta search.
 * @param beta Current beta bound of the alpha-beta search.
 * @param outScore Output parameter receiving the denormalized evaluation score on hit.
 * @param outMove Output parameter receiving the cached packed move on hit (always updated on key match).
 * @param ply Current search ply from root.
 * @return True if a usable cache hit was found, false otherwise.
 */
bool TranspositionTable::probe(uint64_t key, int depth, int alpha, int beta, int& outScore, uint16_t& outMove, int ply) const
{
    size_t index = key & bitmask;
    const TTEntry& entry = table[index];

    // Verify full 64-bit key
    if (entry.key != key)
    {
        return false;
    }

    // Always return best move found in this position if present
    outMove = entry.move;

    // Check if entry depth is sufficient and flag conditions are met
    if (entry.depth >= depth)
    {
        int score = entry.score;
        // Denormalize mate scores relative to root ply
        if (score > MATE_THRESHOLD)
        {
            score = score - ply;
        }
        else if (score < -MATE_THRESHOLD)
        {
            score = score + ply;
        }

        TTFlag flag = static_cast<TTFlag>(entry.flag);
        if (flag == TT_EXACT)
        {
            outScore = score;
            return true;
        }
        if (flag == TT_LOWERBOUND && score >= beta)
        {
            outScore = score;
            return true;
        }
        if (flag == TT_UPPERBOUND && score <= alpha)
        {
            outScore = score;
            return true;
        }
    }

    return false;
}

/**
 * @brief Resets all entries in the table to their default empty state.
 */
void TranspositionTable::clear()
{
    std::fill(table.begin(), table.end(), TTEntry{0, 0, 0, 0, 0, TT_NONE});
}
