#include "core/TranspositionTable.h"
#include <iostream>

TranspositionTable::TranspositionTable(size_t size) : tableSize(size), table(size) 
{
    // Initialize table with empty values if necessary
}

TranspositionTable::~TranspositionTable() 
{
}

void TranspositionTable::put(uint64_t key, int depth, int score, TranspositionFlag flag, Move bestMove)
{
    size_t index = key % tableSize;
    table[index] = {key, depth, score, flag, bestMove};
}

bool TranspositionTable::get(uint64_t key, int depth, int &score, TranspositionFlag &flag, Move &bestMove)
{
    size_t index = key % tableSize;
    if (table[index].key == key) {
        if (table[index].depth >= depth) {
            score = table[index].score;
            flag = table[index].flag;
            bestMove = table[index].bestMove;
            return true;
        }
    }
    return false;
}

void TranspositionTable::clear()
{
    table.assign(tableSize, {0, 0, 0, EXACT, Move()});
}
