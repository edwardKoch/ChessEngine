#ifndef TRANSPOSITION_TABLE_H
#define TRANSPOSITION_TABLE_H

#include <cstdint>
#include <vector>
#include "core/ChessTypes.h"
#include "core/Move.h"

struct TranspositionEntry
{
    uint64_t key;
    int depth;
    int score;
    TranspositionFlag flag;
    Move bestMove;
};

class TranspositionTable
{
public:
    TranspositionTable(size_t size);
    ~TranspositionTable();

    void put(uint64_t key, int depth, int score, TranspositionFlag flag, Move bestMove);
    bool get(uint64_t key, int depth, int &score, TranspositionFlag &flag, Move &bestMove);
    void clear();

private:
    size_t tableSize;
    std::vector<TranspositionEntry> table;
};

#endif // TRANSPOSITION_TABLE_H
