/**
 * @file ChessAI.cpp
 * @author Edward Koch
 * @brief Implements the ChessAI class using single-board Negamax, Quiescence Search, and MVV-LVA move ordering.
 */

#include "core/ChessAI.h"

#include <algorithm>
#include <climits>
#include <iostream>
#include <cstdlib>
#include <ctime>

#include "core/Board.h"
#include "core/Fen.h"
#include "core/Logger.h"
#include "core/TranspositionTable.h"

ChessAI::ChessAI(Colors colorIn, int depthIn)
    : DEPTH(depthIn), nodesSearched(0), aiPlayer(colorIn)
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
}

ChessAI::~ChessAI()
{
}

void ChessAI::setDepth(int strength)
{
    DEPTH = strength;
}

int ChessAI::evaluateSideToMove(Board* board)
{
    int whiteEval = evaluateBoard(board);
    Colors activeColor = board->getFen()->activeColor;
    return (activeColor == WHITE) ? whiteEval : -whiteEval;
}

int ChessAI::getMvvLvaScore(Board* board, const Move& move) const
{
    bool isCap = !board->isSquareEmpty(move.end) || move.isEnPassant;
    if (!isCap && move.targetPromotion == '\0')
    {
        return 0;
    }

    int victimValue = move.isEnPassant ? PAWN_SCORE : (!board->isSquareEmpty(move.end) ? PieceScores[board->getPieceTypeAt(move.end)] : 0);
    int aggressorValue = PieceScores[board->getPieceTypeAt(move.start)];
    return victimValue * 10 - aggressorValue + (move.targetPromotion != '\0' ? QUEEN_SCORE : 0);
}


/**
 * @brief Searches in parallel across root moves and returns the best move for the given color.
 * @param board Pointer to the current Board position to search from.
 * @param alpha Lower bound for alpha-beta pruning.
 * @param beta Upper bound for alpha-beta pruning.
 * @param ply Current search ply depth.
 * @return int Best evaluation score.
 */
int ChessAI::quiescenceSearch(Board* board, int alpha, int beta, int ply)
{
    ++nodesSearched;
    if (ply >= 64)
    {
        return evaluateSideToMove(board);
    }

    Colors us = board->getSideToMove();
    bool inCheck = board->isInCheck(us);

    MoveList moveList;
    board->generateLegalMoves(moveList, us);

    if (moveList.empty())
    {
        return inCheck ? (-MATE_SCORE + ply) : 0;
    }

    int standPat = 0;
    if (!inCheck)
    {
        standPat = evaluateSideToMove(board);
        if (standPat >= beta)
        {
            return beta;
        }
        if (standPat > alpha)
        {
            alpha = standPat;
        }
    }

    std::vector<std::pair<int, Move>> captureMoves;
    for (const auto& m : moveList)
    {
        bool isCap = !board->isSquareEmpty(m.end) || m.isEnPassant;
        if (inCheck || isCap || m.targetPromotion != '\0')
        {
            int score = getMvvLvaScore(board, m);
            captureMoves.push_back({score, m});
        }
    }

    std::sort(captureMoves.begin(), captureMoves.end(), [](const auto& a, const auto& b) {
        return a.first > b.first;
    });

    for (const auto& pair : captureMoves)
    {
        const Move& m = pair.second;

        if (!inCheck && standPat + QUEEN_SCORE + 200 < alpha && m.targetPromotion == '\0')
        {
            continue;
        }

        board->makeMove(m);
        int score = -quiescenceSearch(board, -beta, -alpha, ply + 1);
        board->undoMove();

        if (score >= beta)
        {
            return beta;
        }
        if (score > alpha)
        {
            alpha = score;
        }
    }

    return alpha;
}

int ChessAI::negamax(Board* board, int depth, int alpha, int beta, int ply)
{
    ++nodesSearched;

    if (depth <= 0)
    {
        return quiescenceSearch(board, alpha, beta, ply);
    }

    Colors activeColor = board->getSideToMove();
    MoveList moveList;
    board->generateLegalMoves(moveList, activeColor);

    if (moveList.size() == 0)
    {
        return board->isInCheck(activeColor) ? (-MATE_SCORE + ply) : 0;
    }

    std::vector<std::pair<int, Move>> scoredMoves;
    scoredMoves.reserve(moveList.size());
    for (const auto& m : moveList)
    {
        int score = getMvvLvaScore(board, m);
        scoredMoves.push_back({score, m});
    }

    std::sort(scoredMoves.begin(), scoredMoves.end(), [](const auto& a, const auto& b) {
        return a.first > b.first;
    });

    int bestScore = -31000;

    for (const auto& pair : scoredMoves)
    {
        const Move& m = pair.second;

        board->makeMove(m);
        int score = -negamax(board, depth - 1, -beta, -alpha, ply + 1);
        board->undoMove();

        if (score > bestScore)
        {
            bestScore = score;
        }
        if (score > alpha)
        {
            alpha = score;
        }
        if (alpha >= beta)
        {
            break;
        }
    }

    return bestScore;
}


Move ChessAI::getBestMove(Board* boardIn, Colors color)
{
    (void)color;
    nodesSearched = 0;
    time_t startTime = std::time(nullptr);

    Colors activeColor = boardIn->getSideToMove();
    MoveList moveList;
    boardIn->generateLegalMoves(moveList, activeColor);

    if (moveList.size() == 0)
    {
        return Move();
    }

    Move bestMove = moveList[0];
    int bestScore = -31000;
    int alpha = -31000;
    int beta = 31000;

    std::vector<std::pair<int, Move>> scoredMoves;
    scoredMoves.reserve(moveList.size());
    for (const auto& m : moveList)
    {
        int score = getMvvLvaScore(boardIn, m);
        scoredMoves.push_back({score, m});
    }

    std::sort(scoredMoves.begin(), scoredMoves.end(), [](const auto& a, const auto& b) {
        return a.first > b.first;
    });

    for (const auto& pair : scoredMoves)
    {
        const Move& m = pair.second;

        boardIn->makeMove(m);
        int score = -negamax(boardIn, std::max(0, DEPTH - 1), -beta, -alpha, 1);
        boardIn->undoMove();

        if (score > bestScore)
        {
            bestScore = score;
            bestMove = m;
        }
        if (score > alpha)
        {
            alpha = score;
        }
    }

    time_t endTime = std::time(nullptr);
    double duration = std::difftime(endTime, startTime);
    if (duration < 0.001) duration = 0.001;

    long long nSearched = nodesSearched.load();
    double nps = static_cast<double>(nSearched) / duration;

    Logger::log("ChessAI Search Complete: Depth=%i, Nodes=%lld, Time=%.3fs, NPS=%lld\n",
                DEPTH, nSearched, duration, static_cast<long long>(nps));

    return bestMove;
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
