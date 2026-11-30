//-------------------------------------------------------
//
// File: TranspositionTable.cpp
// Author: Edward Koch
// Description: Implements the TranspositionTable class. See TranspositionTable.h
//              for the full design overview.
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    (orig)    Initial Creation of TranspositionTable
//-------------------------------------------------------
#include "core/TranspositionTable.h"
#include <iostream>

// @purpose: Constructs the table with 'size' pre-allocated slots.
// @parameters: size - number of cache slots
// @return: None
TranspositionTable::TranspositionTable(size_t size) : tableSize(size), table(size)
{
    // All slots are default-initialized to zero by std::vector
}

// Default destructor – std::vector handles its own memory cleanup
TranspositionTable::~TranspositionTable()
{
}

// @purpose: Stores a position entry in the table using always-replace collision policy.
//           The slot is chosen as key % tableSize. The existing entry at that slot is
//           unconditionally overwritten with the new data.
// @parameters: key      - Zobrist hash of the position
//              depth    - search depth of the result
//              score    - evaluation score from search
//              flag     - EXACT, LOWERBOUND, or UPPERBOUND
//              bestMove - best move found in this position
// @return: None
void TranspositionTable::put(uint64_t key, int depth, int score, TranspositionFlag flag, Move bestMove)
{
    size_t index = key % tableSize;   // Simple modulo-hash to find the slot
    table[index] = {key, depth, score, flag, bestMove};
}

// @purpose: Retrieves a cached position entry if it exists and is reliable enough.
//           A cache hit requires: (1) the stored key matches 'key' (no collision),
//           and (2) the stored depth is >= requested 'depth' (search was deep enough).
// @parameters: key      - Zobrist hash of the position to look up
//              depth    - minimum acceptable search depth for a valid hit
//              score    - [out] score from the cached entry (set on hit)
//              flag     - [out] bound type from the cached entry (set on hit)
//              bestMove - [out] best move from the cached entry (set on hit)
// @return: bool - true if a valid cache hit was found; false otherwise
bool TranspositionTable::get(uint64_t key, int depth, int& score, TranspositionFlag& flag, Move& bestMove)
{
    size_t index = key % tableSize;
    if (table[index].key == key) {
        // Key matches – verify the stored entry was searched at sufficient depth
        if (table[index].depth >= depth) {
            score    = table[index].score;
            flag     = table[index].flag;
            bestMove = table[index].bestMove;
            return true;   // Valid cache hit
        }
    }
    return false;   // Cache miss: either different position or insufficient depth
}

// @purpose: Resets all table entries to default (empty) state.
//           Uses EXACT as the placeholder flag for the default Move.
// @return: None
void TranspositionTable::clear()
{
    table.assign(tableSize, {0, 0, 0, EXACT, Move()});
}
