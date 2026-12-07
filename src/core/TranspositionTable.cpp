/**
 * @file TranspositionTable.cpp
 * @author Edward Koch
 * @brief Implements the TranspositionTable class for caching alpha-beta search results.
 *
 * Revision History:
 * - E. Koch | (orig) | Initial Creation of TranspositionTable
 */
#include "core/TranspositionTable.h"
#include <iostream>

/**
 * @brief Constructs a transposition table with the given number of slots.
 * @param size Number of table slots (should be a power of two for performance).
 */
TranspositionTable::TranspositionTable(size_t size) : tableSize(size), table(size)
{
    // All slots are default-initialized to zero by std::vector
}

/**
 * @brief Destroys the TranspositionTable object.
 */
TranspositionTable::~TranspositionTable()
{
}

/**
 * @brief Stores a position entry in the table using an always-replace policy.
 * @param key Zobrist hash of the position being stored.
 * @param depth Search depth of the result.
 * @param score Evaluation score from the search.
 * @param flag EXACT, LOWERBOUND, or UPPERBOUND bound type.
 * @param bestMove Best move found during the search of this position.
 */
void TranspositionTable::put(uint64_t key, int depth, int score, TranspositionFlag flag, Move bestMove)
{
    // Map 64-bit Zobrist key to table slot and overwrite unconditionally
    size_t index = key % tableSize;
    table[index] = {key, depth, score, flag, bestMove};
}

/**
 * @brief Looks up a position in the table and retrieves its cached result if valid.
 * @param key Zobrist hash of the position to look up.
 * @param depth Minimum search depth required for the cached result to be usable.
 * @param score Output parameter receiving the cached evaluation score on hit.
 * @param flag Output parameter receiving the cached bound type on hit.
 * @param bestMove Output parameter receiving the cached best move on hit.
 * @return True if a usable cache hit was found, false otherwise.
 */
bool TranspositionTable::get(uint64_t key, int depth, int& score, TranspositionFlag& flag, Move& bestMove)
{
    size_t index = key % tableSize;
    // Verify full 64-bit key to rule out index collisions
    if (table[index].key == key) {
        // Only reuse cached score if searched at least as deep as requested
        if (table[index].depth >= depth) {
            score    = table[index].score;
            flag     = table[index].flag;
            bestMove = table[index].bestMove;
            return true;   // Valid cache hit
        }
    }
    return false;   // Cache miss: either different position or insufficient depth
}

/**
 * @brief Resets all entries in the table to their default empty state.
 */
void TranspositionTable::clear()
{
    // Re-fill every slot with a zeroed entry and default Move
    table.assign(tableSize, {0, 0, 0, EXACT, Move()});
}
