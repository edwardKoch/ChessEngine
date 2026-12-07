/**
 * @file TranspositionTable.h
 * @author Edward Koch
 * @brief Declares TranspositionEntry and TranspositionTable for caching alpha-beta search results.
 *
 * Implements a fixed-size hash table indexed via key % tableSize with an always-replace
 * collision policy, storing the 64-bit Zobrist key, search depth, score, bound flag, and best move.
 *
 * Revision History:
 * - E. Koch | (orig) | Initial Creation of TranspositionTable
 */
#ifndef TRANSPOSITION_TABLE_H
#define TRANSPOSITION_TABLE_H

#include <cstdint>
#include <vector>
#include "core/ChessTypes.h"
#include "core/Move.h"

/**
 * @brief Represents a single slot in the transposition table.
 */
struct TranspositionEntry
{
    uint64_t        key;        // Zobrist hash key of the stored position
    int             depth;      // Search depth at which this entry was computed
    int             score;      // Evaluation score for this position
    TranspositionFlag flag;     // EXACT, LOWERBOUND, or UPPERBOUND
    Move            bestMove;   // Best move found in this position (for move ordering)
};

/**
 * @brief Fixed-size hash table caching alpha-beta search results.
 */
class TranspositionTable
{
public:
    /**
     * @brief Constructs a transposition table with the given number of slots.
     * @param size Number of table slots (should be a power of two for performance).
     */
    TranspositionTable(size_t size);

    /**
     * @brief Destroys the TranspositionTable object.
     */
    ~TranspositionTable();

    /**
     * @brief Stores a position entry in the table using an always-replace policy.
     * @param key Zobrist hash of the position being stored.
     * @param depth Search depth of the result.
     * @param score Evaluation score from the search.
     * @param flag EXACT, LOWERBOUND, or UPPERBOUND bound type.
     * @param bestMove Best move found during the search of this position.
     */
    void put(uint64_t key, int depth, int score, TranspositionFlag flag, Move bestMove);

    /**
     * @brief Looks up a position in the table and retrieves its cached result if valid.
     * @param key Zobrist hash of the position to look up.
     * @param depth Minimum search depth required for the cached result to be usable.
     * @param score Output parameter receiving the cached evaluation score on hit.
     * @param flag Output parameter receiving the cached bound type on hit.
     * @param bestMove Output parameter receiving the cached best move on hit.
     * @return True if a usable cache hit was found, false otherwise.
     */
    bool get(uint64_t key, int depth, int& score, TranspositionFlag& flag, Move& bestMove);

    /**
     * @brief Resets all entries in the table to their default empty state.
     */
    void clear();

private:
    size_t                      tableSize;   // Number of slots in the table
    std::vector<TranspositionEntry> table;   // The underlying slot storage
};

#endif // TRANSPOSITION_TABLE_H
