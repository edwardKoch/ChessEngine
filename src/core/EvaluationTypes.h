//-------------------------------------------------------
//
// File: EvaluationTypes.h
// Author: Edward Koch
// Description: Holds the Definitions of Evaluations types
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    04/10/23    Initial Creation of Evaluation Types
//-------------------------------------------------------
#pragma once

// Piece Scores
const int PAWN_SCORE = 100; // Base score for a pawn
const int KNIGHT_SCORE = 305; // Score for a knight, better than 3 pawns
const int BISHOP_SCORE = 325; // Score for a bishop
const int ROOK_SCORE = 530; // Score for a rook, better than a minor piece and 2 pawns
const int QUEEN_SCORE = 900; // Score for a queen
const int KING_SCORE = 20000; // Score for a king

const int PROTECTION_SCORE = 1; // Score for protecting a piece
const int MOBILITY_SCORE = 2; // Score for piece mobility

const int CHECK_SCORE = 50; // Penalty for being in check

const int WIN_SCORE = 25000; // Score for winning the game
const int LOSE_SCORE = -25000; // Penalty for losing the game
const int DRAW_SCORE = -200; // Slight penalty for drawing the game

// Index the piece scores by type of piece
const int PieceScores[NUM_PIECES] =
{
    PAWN_SCORE,
    KNIGHT_SCORE,
    BISHOP_SCORE,
    ROOK_SCORE,
    QUEEN_SCORE,
    KING_SCORE
};

// Modify the scores, positive for white, negative for black
const int ScoreModifier[BLACK + 1] = { 1, -1 };

// All of the Piece Square Tables for each piece
#include "PieceSquareTables.inc"
