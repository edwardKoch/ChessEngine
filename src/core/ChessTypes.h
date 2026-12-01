//-------------------------------------------------------
//
// File: ChessTypes.h
// Author: Edward Koch
// Description: Holds the Definitions of chess types
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    03/04/23    Initial Creation of Chess Types
//-------------------------------------------------------
#pragma once

#include <vector>

/**
 * @brief Enum representing the two possible colors of chess pieces.
 */
enum Colors
{
    WHITE,
    BLACK
};

/**
 * @brief Enum representing the different types of chess pieces.
 */
enum PieceTypes
{
    PAWN,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING,
    NUM_PIECES
};

/**
 * @brief Enum representing the squares on a chessboard.
 */
enum Squares
{
    A8, B8, C8, D8, E8, F8, G8, H8,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A1, B1, C1, D1, E1, F1, G1, H1, INVALID
};

/**
 * @brief Typedef for a vector of squares.
 */
typedef std::vector<Squares> sqVector;

/**
 * @brief Enum representing the different modes of a chess game.
 */
enum GameModes
{
    PVP = 1, // Player vs Player
    PVC = 2, // Player vs Computer
    CVC = 3  // Computer vs Computer
};

/**
 * @brief Enum representing the different end results of a chess game.
 */
enum GameResults
{
    IN_PROGRESS,
    WHITE_WIN,
    BLACK_WIN,
    DRAW_50MOVES,
    DRAW_REPETITION,
    DRAW_STALEMATE
};

namespace Chess
{
    /**
     * @brief Array mapping each color to its enemy color.
     */
    static const Colors enemy[2] = { BLACK, WHITE };

    /**
     * @brief Constant representing the number of ranks on a chessboard.
     */
    const int NumRanks = 8;

    /**
     * @brief Constant representing the number of files on a chessboard.
     */
    const int NumFiles = 8;

    /**
     * @brief Constant representing the total number of squares on a chessboard.
     */
    const int NumSquares = NumRanks * NumFiles;

    /**
     * @brief Array mapping file indices to their corresponding letters.
     */
    static const char File[NumFiles] = { 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H' };

    /**
     * @brief Array mapping rank indices to their corresponding numbers.
     */
    static const char Rank[NumRanks] = { '8', '7', '6', '5', '4', '3', '2', '1' };

    /**
     * @brief Array mapping squares to their string representations.
     */
    static const char* SquareChars[NumSquares] =
    {
        "A8", "B8", "C8", "D8", "E8", "F8", "G8", "H8",
        "A7", "B7", "C7", "D7", "E7", "F7", "G7", "H7",
        "A6", "B6", "C6", "D6", "E6", "F6", "G6", "H6",
        "A5", "B5", "C5", "D5", "E5", "F5", "G5", "H5",
        "A4", "B4", "C4", "D4", "E4", "F4", "G4", "H4",
        "A3", "B3", "C3", "D3", "E3", "F3", "G3", "H3",
        "A2", "B2", "C2", "D2", "E2", "F2", "G2", "H2",
        "A1", "B1", "C1", "D1", "E1", "F1", "G1", "H1"
    };

    /**
     * @brief String representing the default starting position of a chess game in FEN notation.
     */
    static const char* startingFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    /**
     * @brief Array mapping endgame conditions to their string representations.
     */
    static const char* EndgameChars[DRAW_STALEMATE + 1] =
    {
        "GAME IN PROGRESS",
        "WHITE WINS",
        "BLACK WINS",
        "DRAW BY 50 MOVE RULE",
        "DRAW BY 3-FOLD REPETITION",
        "DRAW BY STALEMATE"
    };
}

/**
 * @brief Enum representing the flags used in the transposition table.
 */
enum TranspositionFlag
{
    EXACT,
    LOWERBOUND,
    UPPERBOUND
};
