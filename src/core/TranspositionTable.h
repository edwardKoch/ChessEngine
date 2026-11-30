//-------------------------------------------------------
//
// File: TranspositionTable.h
// Author: Edward Koch
// Description: Declares the TranspositionTable class, which implements a
//              fixed-size hash table (TT) used to cache previously-evaluated
//              board positions during alpha-beta search.
//
//              A transposition table avoids re-searching positions that have
//              already been evaluated earlier in the search tree, often via a
//              different move order. Each entry stores the Zobrist hash key,
//              search depth, evaluation score, bound type (EXACT/LOWERBOUND/
//              UPPERBOUND), and the best move found in that position.
//
//              The table uses a simple modulo-based index with always-replace
//              collision resolution: a new entry always overwrites an older
//              entry at the same slot if the key matches or the existing
//              entry has a lower depth.
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    (orig)    Initial Creation of TranspositionTable
//-------------------------------------------------------
#ifndef TRANSPOSITION_TABLE_H
#define TRANSPOSITION_TABLE_H

#include <cstdint>
#include <vector>
#include "core/ChessTypes.h"
#include "core/Move.h"

// -------------------------------------------------------------------------
// TranspositionEntry: a single slot in the transposition table.
//
// Fields:
//   key      - full 64-bit Zobrist hash used to validate the entry (avoid collisions)
//   depth    - search depth at which this entry was stored (deeper = more reliable)
//   score    - the evaluation score for the position
//   flag     - bound type: EXACT (precise score), LOWERBOUND (failed low, alpha cutoff),
//              or UPPERBOUND (failed high, beta cutoff)
//   bestMove - the best move found when this position was searched (used for move ordering)
// -------------------------------------------------------------------------
struct TranspositionEntry
{
    uint64_t        key;        // Zobrist hash key of the stored position
    int             depth;      // Search depth at which this entry was computed
    int             score;      // Evaluation score for this position
    TranspositionFlag flag;     // EXACT, LOWERBOUND, or UPPERBOUND
    Move            bestMove;   // Best move found in this position (for move ordering)
};

// -------------------------------------------------------------------------
// TranspositionTable: fixed-size hash table caching alpha-beta search results.
// -------------------------------------------------------------------------
class TranspositionTable
{
public:
    // @purpose: Constructs a transposition table with the given number of slots.
    //           All entries are default-initialized to zero / empty state.
    // @parameters: size - number of table slots (should be a power of two for performance)
    // @return: None
    TranspositionTable(size_t size);

    // Default destructor
    ~TranspositionTable();

    // @purpose: Stores a new entry in the table.
    //           Uses key % tableSize to find the slot. Always overwrites the existing
    //           entry at that slot (always-replace policy).
    // @parameters: key      - Zobrist hash of the position being stored
    //              depth    - search depth of the result (deeper = more authoritative)
    //              score    - evaluation score from the search
    //              flag     - EXACT, LOWERBOUND, or UPPERBOUND bound type
    //              bestMove - best move found during the search of this position
    // @return: None
    void put(uint64_t key, int depth, int score, TranspositionFlag flag, Move bestMove);

    // @purpose: Looks up a position in the table and retrieves its cached result.
    //           Returns true only when the stored key matches and the stored depth
    //           is at least as deep as the requested depth (ensuring the cached
    //           result is reliable enough for the current search).
    // @parameters: key      - Zobrist hash of the position to look up
    //              depth    - minimum depth required for the cached result to be usable
    //              score    - [out] evaluation score if entry is found and valid
    //              flag     - [out] bound type if entry is found and valid
    //              bestMove - [out] best move if entry is found and valid
    // @return: bool - true if a usable cache hit was found, false otherwise
    bool get(uint64_t key, int depth, int& score, TranspositionFlag& flag, Move& bestMove);

    // @purpose: Resets all entries in the table to their default (empty) state.
    //           Should be called at the start of a new game or after significant
    //           position changes to avoid stale hash collisions.
    // @return: None
    void clear();

private:
    size_t                      tableSize;   // Number of slots in the table
    std::vector<TranspositionEntry> table;   // The underlying slot storage
};

#endif // TRANSPOSITION_TABLE_H
