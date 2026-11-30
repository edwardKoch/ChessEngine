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

        /**
         * @brief Default-constructs a pvNode with zero evaluation and an empty variation.
         * @note Initializes eval to 0 and default-constructs variation.
         */
        pvNode() : eval(0), variation() { ; }
    };

    // Struct to hold parallel task results
    struct RootMoveTask
    {
        Move move;
        int eval;
        mvVector variation;
    };

    /**
     * @brief Constructs a ChessAI instance with the given playing color and search depth.
     * @param colorIn Side the AI plays (WHITE or BLACK).
     * @param depthIn Base search depth in plies.
     * @note Initializes nodesSearched to 0 and seeds the C RNG via srand(time(NULL)).
     */
    ChessAI(Colors colorIn, int depthIn);

    /**
     * @brief Destroys the ChessAI instance.
     * @note Default empty destructor; no dynamic resources are owned directly.
     */
    ~ChessAI();

    /**
     * @brief Sets the base search depth used by getBestMove().
     * @param strength Search depth in plies assigned to DEPTH.
     * @note Mutates the internal DEPTH configuration.
     */
    void setDepth(int strength);

    /**
     * @brief Searches in parallel across root moves and returns the best move for the given color.
     * @param boardIn Pointer to the current Board position to search from.
     * @param color Side to move (WHITE maximizes, BLACK minimizes).
     * @return Move Best move at the front of the selected principal variation.
     * @note Logs search stats, updates lastPV for next-turn move ordering, and resets nodesSearched to 0.
     */
    Move getBestMove(Board *boardIn, Colors color);

    /**
     * @brief Evaluates a single root move on an isolated board clone for worker threads.
     * @param rootBoard Pointer to the root Board position to clone.
     * @param move Root Move candidate to play and evaluate.
     * @param depth Remaining search depth after the root move.
     * @param alpha Initial alpha bound passed to miniMax().
     * @param beta Initial beta bound passed to miniMax().
     * @param nextColor Side to move after playing move.
     * @return RootMoveTask Struct holding the root move, its score, and its principal variation.
     * @note Clones rootBoard, plays move, calls PV miniMax(), and deletes the cloned Board before returning.
     */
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

    /**
     * @brief Recursively searches the game tree with alpha-beta pruning and builds the principal variation.
     * @param board Pointer to the Board to search from (mutated via makeMove/undoMove).
     * @param moveBefore Move that led to the current board state, prepended to the returned variation.
     * @param depth Remaining search depth in plies (leaf evaluation when depth <= 0).
     * @param alpha Best guaranteed score for maximizing WHITE.
     * @param beta Best guaranteed score for minimizing BLACK.
     * @param color Side to move at this search node (WHITE or BLACK).
     * @return ChessAI::pvNode Best evaluation score and corresponding move sequence from this node.
     * @note Increments atomic nodesSearched on entry; evaluates board at depth <= 0 or non-IN_PROGRESS status.
     */
    ChessAI::pvNode miniMax(Board* board, Move moveBefore, int depth, int alpha, int beta, Colors color);

    /**
     * @brief Score-only recursive alpha-beta minimax search without principal-variation tracking.
     * @param board Pointer to the Board to search from (mutated via makeMove/undoMove).
     * @param depth Remaining search depth in plies (leaf evaluation when depth <= 0).
     * @param alpha Best guaranteed score for maximizing WHITE.
     * @param beta Best guaranteed score for minimizing BLACK.
     * @param color Side to move at this search node (WHITE or BLACK).
     * @return int Best evaluation score reachable from this position.
     * @note Increments atomic nodesSearched on entry; currently unreferenced by public search entry points.
     */
    int miniMax(Board* board, int depth, int alpha, int beta, Colors color);

    /**
     * @brief Reorders candidate moves in place to improve alpha-beta pruning efficiency.
     * @param board Pointer to the current Board (unused in current implementation).
     * @param moves Pointer to the move vector to reorder in place.
     * @note Reverses Black's move list and moves any entries matching lastPV to the front.
     */
    void moveOrdering(Board* board, mvVector *moves);

    /**
     * @brief Computes a static heuristic score for the given board position from White's perspective.
     * @param board Pointer to the Board to evaluate.
     * @return int Composite score (positive favors White, negative favors Black).
     * @note Sums material, protection, check, and endgame score components.
     */
    int evaluateBoard(Board* board);

    /**
     * @brief Calculates net material score across all 64 squares.
     * @param board Pointer to the Board to evaluate.
     * @return int Material balance (positive favors White, negative favors Black).
     * @note Iterates A8..H1 and sums PieceScores[pt] * ScoreModifier[c] for occupied squares.
     */
    int calculateMaterialScore(Board* board);

    /**
     * @brief Placeholder for computing a piece-square table evaluation modifier for a piece.
     * @param board Pointer to the Board being evaluated (unused).
     * @param piece Pointer to the Piece being evaluated (unused).
     * @return int Always returns 0 in the current implementation.
     * @note Stubbed method reserved for future PSQT evaluation.
     */
    int getPsqtModifier(Board* board, Piece *piece);

    /**
     * @brief Checks whether the board position qualifies as an endgame.
     * @param board Pointer to the Board to inspect.
     * @return bool True if neither 'Q' nor 'q' is present in charBoard, false otherwise.
     * @note Scans all 64 entries of board->getCharBoard() for queens.
     */
    bool isEndgame(Board* board);

    /**
     * @brief Calculates the mobility score difference between White and Black legal moves.
     * @param board Pointer to the Board to evaluate.
     * @return int Signed mobility score scaled by MOBILITY_SCORE.
     * @note Invokes getAllMoves() for both WHITE and BLACK, which recalculates each side's legal moves.
     */
    int calculateMobilityScore(Board* board);

    /**
     * @brief Placeholder for computing piece-protection evaluation score.
     * @param board Pointer to the Board being evaluated (unused).
     * @return int Always returns 0 in the current implementation.
     * @note Stubbed method reserved for future friendly-piece protection scoring.
     */
    int calculateProtectionScore(Board* board);

    /**
     * @brief Calculates a bonus or penalty if either king has recorded check paths.
     * @param board Pointer to the Board to inspect.
     * @return int CHECK_SCORE if Black check paths are non-empty, -CHECK_SCORE if White check paths are non-empty, else 0.
     * @note Queries board->getCheckPaths() for BLACK first, then WHITE.
     */
    int calculateCheckScore(Board* board);

    /**
     * @brief Computes a terminal score adjustment based on the board's game status.
     * @param board Pointer to the Board to inspect.
     * @return int WIN_SCORE for WHITE_WIN, -WIN_SCORE for BLACK_WIN, scaled DRAW_SCORE for draws, or 0 if IN_PROGRESS.
     * @note Multiplies DRAW_SCORE by ScoreModifier[activeColor] for non-win terminal states.
     */
    int calculateEndgameScore(Board* board);
};

#endif // CHESS_AI_H
