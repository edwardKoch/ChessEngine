//-------------------------------------------------------
//
// File: ChessAI.h
// Author: Edward Koch
// Description: Holds the declaration of the ChessAI Class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    04/10/23    Initial Creation of ChessAI class
//-------------------------------------------------------
#ifndef CHESS_AI_H
#define CHESS_AI_H

#include <atomic>
#include <string>
#include <future>

#include <map>

#include "core/ChessTypes.h"
#include "core/EvaluationTypes.h"
#include "core/Move.h"

// Forward Declarations
class Board;
class Piece;

class ChessAI
{
public:
    // Struct to track the best variation
    struct pvNode
    {
        int eval;
        mvVector variation;

        pvNode() : eval(0), variation() { ; }
    };

    // Struct to hold parallel task results
    struct RootMoveTask
    {
        Move move;
        int eval;
        mvVector variation;
    };

    ChessAI(Colors colorIn, int depthIn);

    // Default Destructor
    ~ChessAI();

    // @purpose: Sets the depth of the AI
    // @parameters: Depth of AI
    // @return: None
    void setDepth(int strength);

    // @purpose: Get the Best move for a given color
    // @parameters: Board object
    // @return: The best move to make
    Move getBestMove(Board *boardIn, Colors color);

    // @purpose: Helper for worker threads to evaluate a root move
    // @parameters: Board* rootBoard, Move move, int depth, int alpha, int beta, Colors nextColor
    // @return: Resulting evaluation and variation
    RootMoveTask evaluateRootMove(Board *rootBoard, Move move, int depth, int alpha, int beta, Colors nextColor);

private:
    // How far to Search
    int DEPTH;

    // How many Nodes were searched
    std::atomic<int> nodesSearched;

    // What Color the AI is playing
    Colors aiPlayer;

    // Stores the PV from last search
    mvVector lastPV;

    // @purpose: Calculate the move score recursively using the MiniMax algorithm with AlphaBeta Pruning
    // @parameters: Board* board, int depth to search, Color to represent Min(Black) and Max(White)
    // @return: Node of the best move and it's evaluation
    ChessAI::pvNode miniMax(Board* board, Move moveBefore, int depth, int alpha, int beta, Colors color);

    // @purpose: Calculate the move score recursively using the MiniMax algorithm with AlphaBeta Pruning
    // @parameters: Board* board, int depth to search, Color to represent Min(Black) and Max(White)
    // @return: Node of the best move and it's evaluation
    int miniMax(Board* board, int depth, int alpha, int beta, Colors color);

    // @purpose: Orders the moves for a best-first search
    // @parameters: Board* board, List of moves to order
    // @return: None
    void moveOrdering(Board* board, mvVector *moves);

    // @purpose: Calculate the score for a given board
    // @parameters: Board* board
    // @return: score for the position
    int evaluateBoard(Board* board);

    // @purpose: Calculate the Material Score for a position
    // @parameters: Board* board
    // @return: material score for the position
    int calculateMaterialScore(Board* board);

    // @purpose: Get the PIece Square Table Modifier for a given piece
    // @parameters: Board* board, Pice object to evaluate
    // @return: PSQT Modifier (addition)
    int getPsqtModifier(Board* board, Piece *piece);

    // @purpose: Checks if the board is in the endgame
    // @parameters: Board* board
    // @return: true if endgame, false otherwise
    bool isEndgame(Board* board);

    // @purpose: Calculate the Mobility Score for a position
    // @parameters: Board* board
    // @return: Mobility score for the position
    int calculateMobilityScore(Board* board);

    // @purpose: Calculate the Protection Score for a position
    // @parameters: Board* board
    // @return: Protection score for the position
    int calculateProtectionScore(Board* board);

    // @purpose: Calculate the Check Score for a position
    // @parameters: Board* board
    // @return: Check score for the position
    int calculateCheckScore(Board* board);

    // @purpose: Calculate the Endgame Score for a position
    // @parameters: Board* board
    // @return: Endgame score for the position
    int calculateEndgameScore(Board* board);
};

#endif // CHESS_AI_H
