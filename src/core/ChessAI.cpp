//-------------------------------------------------------
//
// File: ChessAI.cpp
// Author: Edward Koch
// Description: Holds the definitions of the ChessAI Class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    04/10/23    Initial Creation of ChessAI class
//-------------------------------------------------------
#include <algorithm>
#include <stdlib.h>
#include <time.h>

#include "Board.h"
#include "ChessAI.h"
#include "core/ChessTypes.h"
#include "core/EvaluationTypes.h"
#include "core/Logger.h"
#include "pieces/Piece.h"

/**
 * @brief Constructs a ChessAI instance with the given playing color and search depth.
 * @param colorIn Side the AI plays (WHITE or BLACK).
 * @param depthIn Base search depth in plies.
 * @note Initializes nodesSearched to 0 and seeds the C RNG via srand(time(NULL)).
 */
ChessAI::ChessAI(Colors colorIn, int depthIn)
    : DEPTH(depthIn),
      nodesSearched(0),
      aiPlayer(colorIn)
{
    // Seed C pseudo-random generator with current wall-clock timestamp
    srand(static_cast<unsigned int>(time(NULL)));
}

/**
 * @brief Destroys the ChessAI instance.
 * @note Default empty destructor; no dynamic resources are owned directly.
 */
ChessAI::~ChessAI()
{

}

/**
 * @brief Sets the base search depth used by getBestMove().
 * @param strength Search depth in plies assigned to DEPTH.
 * @note Mutates the internal DEPTH configuration.
 */
void ChessAI::setDepth(int strength)
{
    // Update configured search depth in plies
    DEPTH = strength;
}

/**
 * @brief Searches in parallel across root moves and returns the best move for the given color.
 * @param boardIn Pointer to the current Board position to search from.
 * @param color Side to move (WHITE maximizes, BLACK minimizes).
 * @return Move Best move at the front of the selected principal variation.
 * @note Logs search stats, updates lastPV for next-turn move ordering, and resets nodesSearched to 0.
 */
Move ChessAI::getBestMove(Board* boardIn, Colors color)
{
    // Store the best possible move
    pvNode bestPath;
    pvNode tmpNode;

    // Initial Alpha and Beta Values
    int alpha = INT_MIN;
    int beta = INT_MAX;

    // Print out the evaluation of the current position
    Logger::log("Current Eval: %i\n", evaluateBoard(boardIn));

    // Disable all print Statements while searching
    Logger::disable();

    // Time the execution
    time_t start;
    time_t stop;
    time(&start);

    // Retrieve and order root legal moves before distributing work across threads
    mvVector allMoves = (color == WHITE) ? *boardIn->getAllMoves(WHITE) : *boardIn->getAllMoves(BLACK);
    moveOrdering(boardIn, &allMoves);

    // Partition root moves evenly across available hardware concurrency threads
    unsigned int numThreads = std::max(1u, std::thread::hardware_concurrency());
    size_t numMoves = allMoves.size();
    size_t chunkSize = (numMoves + numThreads - 1) / numThreads;
    
    std::vector<std::future<std::vector<RootMoveTask>>> futures;
    Colors nextColor = (color == WHITE) ? BLACK : WHITE;

    // Launch an async worker task for each slice of root moves
    for (size_t i = 0; i < numMoves; i += chunkSize) {
        size_t end = std::min(i + chunkSize, numMoves);
        std::vector<Move> chunk(allMoves.begin() + i, allMoves.begin() + end);
        
        futures.push_back(std::async(std::launch::async, [this, boardIn, chunk, nextColor]() {
            std::vector<RootMoveTask> results;
            // Evaluate each root move on an independent Board clone
            for (const auto& move : chunk) {
                results.push_back(this->evaluateRootMove(boardIn, move, DEPTH - 1, INT_MIN, INT_MAX, nextColor));
            }
            return results;
        }));
    }

    // Collect thread results and select maximum score for White or minimum score for Black
    for (auto& fut : futures) {
        std::vector<RootMoveTask> chunkResults = fut.get();
        for (const auto& result : chunkResults) {
            if (color == WHITE) {
                // Maximizing White: choose root move yielding highest evaluation score
                if (result.eval > alpha) {
                    bestPath.eval = result.eval;
                    bestPath.variation = result.variation;
                    alpha = result.eval;
                }
            } else {
                // Minimizing Black: choose root move yielding lowest evaluation score
                if (result.eval < beta) {
                    bestPath.eval = result.eval;
                    bestPath.variation = result.variation;
                    beta = result.eval;
                }
            }
        }
    }

    // Compute elapsed search duration
    time(&stop);
    double execution = difftime(stop, start);
    int mins = static_cast<int>(execution) / 60;
    int secs = static_cast<int>(execution) % 60;

    // Re-enable the Logger and print best move and PV information
    Logger::enable();
    Logger::log("Searched %i Nodes in %i min %i sec\n", nodesSearched.load(), mins, secs);
    Logger::log("The best move I found was ");
    bestPath.variation.front().printMove(true);
    Logger::log("The principal variation I found was ");
    if (color == BLACK)
    {
        Logger::log(" ..");
    }
    // Clear previous turn's PV before storing the newly discovered line
    lastPV.clear();
    
    // Traverse the Principal Variation
    for (mvVector::iterator it = bestPath.variation.begin();
        it != bestPath.variation.end();
        ++it)
    {
        it->printMove(false);

        // Save the PV for move ordering next turn
        lastPV.push_back(*it);
    }
    Logger::log("\n\n");

    // Reset all turn based variables
    nodesSearched = 0;

    // Return the best move that was found
    return bestPath.variation.front();
}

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
ChessAI::pvNode ChessAI::miniMax(Board* board, Move moveBefore, int depth, int alpha, int beta, Colors color)
{
    pvNode myNode;

    // Track how many nodes are being searched
    ++nodesSearched;

    // If we have reached a terminal node, evaluate the board
    if (depth <= 0 || board->getGameStatus() != IN_PROGRESS)
    {
        myNode.eval = evaluateBoard(board);
        myNode.variation.push_back(moveBefore);
        return myNode;
    }

    pvNode tmpNode;

    // Evaluate for the Maximizing Player (White)
    if (color == WHITE)
    {
        int maxEvaluation = INT_MIN;
        int currentEvaluation = INT_MIN;
        // Generate and order all legal White moves
        mvVector allMoves = *board->getAllMoves(WHITE);
        moveOrdering(board, &allMoves);

        // Loop through all possible moves for White
        for (mvVector::iterator it = allMoves.begin(); it != allMoves.end(); ++it)
        {
            // Make a candidate move
            board->makeMove(*it);

            // Evaluate the subtree from Black's perspective
            tmpNode = miniMax(board, board->getMoveHistory()->back(), depth - 1, alpha, beta, BLACK);
            currentEvaluation = tmpNode.eval;

            // Undo the move
            board->undoMove();

            // Record new best score and prepend moveBefore to the child's PV
            if (currentEvaluation > maxEvaluation)
            {
                myNode.eval = currentEvaluation;
                myNode.variation.clear();
                myNode.variation.push_back(moveBefore);
                myNode.variation.insert(myNode.variation.end(),
                    tmpNode.variation.begin(),
                    tmpNode.variation.end());

                maxEvaluation = currentEvaluation;
            }
            // Tighten White's lower bound
            if (currentEvaluation > alpha)
            {
                alpha = currentEvaluation;
            }
            // Prune remaining branches if minimizing Black already has a better option
            if (beta <= alpha)
            {
                break;
            }
        }
        return myNode;
    }
    // Evaluate the Minimizing Player (Black)
    else
    {
        int minEvaluation = INT_MAX;
        int currentEvaluation = INT_MAX;
        // Generate and order all legal Black moves
        mvVector allMoves = *board->getAllMoves(BLACK);
        moveOrdering(board, &allMoves);

        // Loop through all possible moves for Black
        for (mvVector::iterator it = allMoves.begin(); it != allMoves.end(); ++it)
        {
            // Make a candidate move
            board->makeMove(*it);

            // Evaluate the subtree from White's perspective
            tmpNode = miniMax(board, board->getMoveHistory()->back(), depth - 1, alpha, beta, WHITE);
            currentEvaluation = tmpNode.eval;

            // Undo the move
            board->undoMove();

            // Record new best minimizing score and prepend moveBefore to the child's PV
            if (currentEvaluation < minEvaluation)
            {
                myNode.eval = currentEvaluation;
                myNode.variation.clear();
                myNode.variation.push_back(moveBefore);
                myNode.variation.insert(myNode.variation.end(), 
                    tmpNode.variation.begin(), 
                    tmpNode.variation.end());

                minEvaluation = currentEvaluation;
            }
            // Tighten Black's upper bound
            if (currentEvaluation < beta)
            {
                beta = currentEvaluation;
            }
            // Prune remaining branches if maximizing White already has a better option
            if (beta <= alpha)
            {
                break;
            }
        }
        return myNode;
    }
}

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
int ChessAI::miniMax(Board* board, int depth, int alpha, int beta, Colors color)
{
    // Track how many nodes are being searched
    ++nodesSearched;

    // Check if the game is over
    GameResults result = board->getGameStatus();

    // If we have reached a terminal node, evaluate the board
    if (depth <= 0 || result != IN_PROGRESS)
    {
        return evaluateBoard(board);
    }

    // Evaluate for the Maximizing Player (White)
    if (color == WHITE)
    {
        int maxEvaluation = INT_MIN;
        int currentEvaluation = INT_MIN;
        // Generate and order all legal White moves
        mvVector allMoves = *board->getAllMoves(WHITE);
        moveOrdering(board, &allMoves);

        // Loop through all possible moves for White
        for (mvVector::iterator it = allMoves.begin(); it != allMoves.end(); ++it)
        {
            // Make a candidate move
            board->makeMove(*it);
            
            // Evaluate the subtree from Black's perspective
            currentEvaluation = miniMax(board, depth - 1, alpha, beta, BLACK);
            // Undo the move
            board->undoMove();

            // Update best maximizing score and alpha bound
            if (currentEvaluation > maxEvaluation)
            {
                maxEvaluation = currentEvaluation;
            }
            if (currentEvaluation > alpha)
            {
                alpha = currentEvaluation;
            }
            // Beta cutoff: Black will avoid this line
            if (beta <= alpha)
            {
                break;
            }
        }
        return maxEvaluation;
    }
    // Evaluate the Minimizing Player (Black)
    else
    {
        int minEvaluation = INT_MAX;
        int currentEvaluation = INT_MAX;
        // Generate and order all legal Black moves
        mvVector allMoves = *board->getAllMoves(BLACK);
        moveOrdering(board, &allMoves);

        // Loop through all possible moves for Black
        for (mvVector::iterator it = allMoves.begin(); it != allMoves.end(); ++it)
        {
            // Make a candidate move
            board->makeMove(*it);
            
            // Evaluate the subtree from White's perspective
            currentEvaluation = miniMax(board, depth - 1, alpha, beta, WHITE);
            // Undo the move
            board->undoMove();

            // Update best minimizing score and beta bound
            if (currentEvaluation < minEvaluation)
            {
                minEvaluation = currentEvaluation;
            }
            if (currentEvaluation < beta)
            {
                beta = currentEvaluation;
            }
            // Alpha cutoff: White will avoid this line
            if (beta <= alpha)
            {
                break;
            }
        }
        return minEvaluation;
    }
}

/**
 * @brief Reorders candidate moves in place to improve alpha-beta pruning efficiency.
 * @param board Pointer to the current Board (unused in current implementation).
 * @param moves Pointer to the move vector to reorder in place.
 * @note Reverses Black's move list and moves any entries matching lastPV to the front.
 */
void ChessAI::moveOrdering(Board* board, mvVector* moves)
{
    (void)board;
    // Nothing to order when the move list is empty
    if (moves->empty()) return;

    Colors activeColor = moves->front().colorMoved;

    // Search the most advanced pieces first
    // If the pieces are White, search from the top of the board down
    // Moves are currently generated from A8 -> H1 so no change needed for white

    // If the pieces are Black, search from the bottom of the board up
    if (activeColor == BLACK)
    {
        std::reverse(moves->begin(), moves->end());
    }

    // Extract any moves matching the previous search's PV and place them first
    mvVector pvMoves;
    for (mvVector::iterator it = lastPV.begin(); it != lastPV.end(); ++it)
    {
        mvVector::iterator jt = std::find(moves->begin(), moves->end(), *it);
        if (jt != moves->end())
        {
            pvMoves.push_back(*jt);
            moves->erase(jt);
        }
    }

    // Prepend collected PV moves to the front of the candidate list
    moves->insert(moves->begin(), pvMoves.begin(), pvMoves.end());

}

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
ChessAI::RootMoveTask ChessAI::evaluateRootMove(Board* rootBoard, Move move, int depth, int alpha, int beta, Colors nextColor)
{
    // Clone the root board for thread isolation
    Board* localBoard = rootBoard->clone();
    
    // Make the root move
    localBoard->makeMove(move);
    
    // Evaluate the resulting position
    pvNode result = miniMax(localBoard, localBoard->getMoveHistory()->back(), depth, alpha, beta, nextColor);
    
    // Package root move evaluation result and release the cloned Board
    RootMoveTask task;
    task.move = move;
    task.eval = result.eval;
    task.variation = result.variation;
    
    delete localBoard;
    return task;
}


/**
 * @brief Computes a static heuristic score for the given board position from White's perspective.
 * @param board Pointer to the Board to evaluate.
 * @return int Composite score (positive favors White, negative favors Black).
 * @note Sums material, protection, check, and endgame score components.
 */
int ChessAI::evaluateBoard(Board* board)
{
    int score = 0;

    // Aggregate relative heuristic terms (positive favors White, negative favors Black)
    score = calculateMaterialScore(board);
    score += calculateProtectionScore(board);
    score += calculateCheckScore(board);
    score += calculateEndgameScore(board);

    return score;
}

/**
 * @brief Calculates net material score across all 64 squares.
 * @param board Pointer to the Board to evaluate.
 * @return int Material balance (positive favors White, negative favors Black).
 * @note Iterates A8..H1 and sums PieceScores[pt] * ScoreModifier[c] for occupied squares.
 */
int ChessAI::calculateMaterialScore(Board* board)
{
    int score = 0;

    // Scan all 64 squares from A8 to H1 and sum signed piece material values
    for (int square = A8; square <= H1; ++square)
    {
        Squares sq = (Squares)square;
        // Skip vacant squares
        if (board->isSquareEmpty(sq)) continue;

        PieceTypes pt = board->getPieceTypeAt(sq);
        Colors c = board->getPieceColorAt(sq);

        // Add this piece's material value, multiplied by the color's sign modifier:
        // +PieceScore for white pieces, -PieceScore for black pieces
        score += (PieceScores[pt] * ScoreModifier[c]);
    }

    return score;
}

/**
 * @brief Placeholder for computing a piece-square table evaluation modifier for a piece.
 * @param board Pointer to the Board being evaluated (unused).
 * @param piece Pointer to the Piece being evaluated (unused).
 * @return int Always returns 0 in the current implementation.
 * @note Stubbed method reserved for future PSQT evaluation.
 */
int ChessAI::getPsqtModifier(Board* board, Piece* piece)
{
    // Suppress unused parameter warnings; piece-square tables not yet implemented
    (void)board;
    (void)piece;
    return 0;
}

/**
 * @brief Checks whether the board position qualifies as an endgame.
 * @param board Pointer to the Board to inspect.
 * @return bool True if neither 'Q' nor 'q' is present in charBoard, false otherwise.
 * @note Scans all 64 entries of board->getCharBoard() for queens.
 */
bool ChessAI::isEndgame(Board* board)
{
    // Currently, the definition of 'EndGame' is the absence of queens
    
    // Check if there are no more queens on the board and exit early if one is found
    for (int i = 0; i < Chess::NumSquares; ++i)
    {
        if (board->getCharBoard()[i] == 'Q' ||
            board->getCharBoard()[i] == 'q')
        {
            return false;
        }
    }

    // No queens present on the board
    return true;
}

/**
 * @brief Calculates the mobility score difference between White and Black legal moves.
 * @param board Pointer to the Board to evaluate.
 * @return int Signed mobility score scaled by MOBILITY_SCORE.
 * @note Invokes getAllMoves() for both WHITE and BLACK, which recalculates each side's legal moves.
 */
int ChessAI::calculateMobilityScore(Board* board)
{
    // Query legal move counts for each side to quantify mobility differential
    size_t whiteMobility = board->getAllMoves(WHITE)->size();
    size_t blackMobility = board->getAllMoves(BLACK)->size();

    // Positive if White has mobility advantage, negative if Black has advantage
    return static_cast<int>(whiteMobility - blackMobility) * MOBILITY_SCORE;
}

/**
 * @brief Placeholder for computing piece-protection evaluation score.
 * @param board Pointer to the Board being evaluated (unused).
 * @return int Always returns 0 in the current implementation.
 * @note Stubbed method reserved for future friendly-piece protection scoring.
 */
int ChessAI::calculateProtectionScore(Board* board)
{
    // Suppress unused parameter warning; piece protection evaluation not yet implemented
    (void)board;
    // TODO - Check for friendly pieces in the move list
    return 0;
}

/**
 * @brief Calculates a bonus or penalty if either king has recorded check paths.
 * @param board Pointer to the Board to inspect.
 * @return int CHECK_SCORE if Black check paths are non-empty, -CHECK_SCORE if White check paths are non-empty, else 0.
 * @note Queries board->getCheckPaths() for BLACK first, then WHITE.
 */
int ChessAI::calculateCheckScore(Board* board)
{

    // Check if the Black King is check
    if (!board->getCheckPaths(BLACK)->empty())
    {
        // If Black is in check, that is good for white
        return CHECK_SCORE;
    }

    // Check if the White King is in check
    if (!board->getCheckPaths(WHITE)->empty())
    {
        // If White is in check, that is bad for white
        return -CHECK_SCORE;
    }

    // Neither king is currently in check
    return 0;
}

/**
 * @brief Computes a terminal score adjustment based on the board's game status.
 * @param board Pointer to the Board to inspect.
 * @return int WIN_SCORE for WHITE_WIN, -WIN_SCORE for BLACK_WIN, scaled DRAW_SCORE for draws, or 0 if IN_PROGRESS.
 * @note Multiplies DRAW_SCORE by ScoreModifier[activeColor] for non-win terminal states.
 */
int ChessAI::calculateEndgameScore(Board* board)
{
    GameResults result = board->getGameStatus();
    // If no endgame condition, then no effect on score
    if (result == IN_PROGRESS) return 0;

    // Return +/- WIN_SCORE for decisive checkmate results
    if (result == WHITE_WIN)
    {
        return WIN_SCORE;
    }

    if (result == BLACK_WIN)
    {
        return -WIN_SCORE;
    }

    // In order to attempt to avoid draws, return a modified value based on who's turn it is
    // Return a negative draw score for white 
    // Return a positive draw score for black
    return DRAW_SCORE * ScoreModifier[board->getFen()->activeColor];
}
