#pragma once
#include "core/ChessTypes.h"
#include "core/Move.h"

class MoveList {
private:
    Move moves[256];
    int count;

public:
    MoveList() : count(0) {}

    void add(Move m) {
        if (count < 256) {
            moves[count++] = m;
        }
    }

    int size() const { return count; }
    bool empty() const { return count == 0; }

    Move* begin() { return moves; }
    Move* end() { return moves + count; }
    const Move* begin() const { return moves; }
    const Move* end() const { return moves + count; }

    Move& operator[](int index) { return moves[index]; }
    const Move& operator[](int index) const { return moves[index]; }
};

struct StateInfo {
    uint8_t castlingRights;
    Squares epSquare;
    int fiftyMoveRule;
    uint64_t zobristKey;
    PieceTypes capturedPiece;
};
