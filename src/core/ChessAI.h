#ifndef CHESS_AI_H
#define CHESS_AI_H

#include <atomic>
#include <vector>

#include "core/ChessTypes.h"
#include "core/EvaluationTypes.h"
#include "core/Move.h"

// Forward Declarations
class Board;

class ChessAI
{
public:
    ChessAI(Colors colorIn, int depthIn);
    ~ChessAI();

    void setDepth(int strength);
    Move getBestMove(Board *boardIn, Colors color);

private:
    int DEPTH;
    std::atomic<int> nodesSearched;
    Colors aiPlayer;
    mvVector lastPV;

    int evaluateSideToMove(Board* board);
    int getMvvLvaScore(Board* board, const Move& move) const;
    int quiescenceSearch(Board* board, int alpha, int beta, int ply);
    int negamax(Board* board, int depth, int alpha, int beta, int ply);
    int evaluateBoard(Board* board);
    int calculateMaterialScore(Board* board);
    bool isEndgame(Board* board);
    int calculateMobilityScore(Board* board);
    int calculateProtectionScore(Board* board);
    int calculateCheckScore(Board* board);
    int calculateEndgameScore(Board* board);
};

#endif // CHESS_AI_H





