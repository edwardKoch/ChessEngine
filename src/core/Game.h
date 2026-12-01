//-------------------------------------------------------
//
// File: Game.h
// Author: Edward Koch
// Description: Holds the declaration of the Game Class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    03/05/23    Initial Creation of Game class
//-------------------------------------------------------
#ifndef GAME_H
#define GAME_H

#include "core/ChessAI.h"
#include "ui/ChessGraphics.h"
#include "core/ChessTypes.h"

// Forward Declarations
class Board;

/**
 * @brief Represents the main game logic and state.
 */
class Game
{
public:
    /**
     * @brief Default constructor for the Game class.
     */
    Game();

    /**
     * @brief Default destructor for the Game class.
     */
    ~Game();

    /**
     * @brief Sets the FEN (Forsyth-Edwards Notation) string for the board.
     * @param fen The FEN string representing the board state.
     */
    void setFen(const char* fen);

    /**
     * @brief Starts the game loop, drawing the board and handling turns/move making.
     */
    void play();

private:
    /**
     * @brief Pointer to the board object where the game is played.
     */
    Board* board;

    /**
     * @brief The mode in which the game is launched (e.g., PVP, PVC, CVC).
     */
    GameModes mode;

    /**
     * @brief The color of the human player.
     */
    Colors human;

    /**
     * @brief AI for the white player.
     */
    ChessAI whiteAI;

    /**
     * @brief AI for the black player.
     */
    ChessAI blackAI;

    /**
     * @brief Flag indicating if the white AI is enabled.
     */
    bool whiteAIEnabled;

    /**
     * @brief Depth of the search for the white AI.
     */
    int whiteAIDepth;

    /**
     * @brief Flag indicating if the black AI is enabled.
     */
    bool blackAIEnabled;

    /**
     * @brief Depth of the search for the black AI.
     */
    int blackAIDepth;

    /**
     * @brief Holds the result of the game.
     */
    GameResults result;

    /**
     * @brief Pointer to a vector of moves.
     */
    mvVector* currentMoves;

    /**
     * @brief The currently selected square on the board.
     */
    Squares selectedSquare;

    /**
     * @brief Pointer to the graphics driver for rendering the game.
     */
    ChessGraphics* drawer;

    /**
     * @brief Prompts the user to select game settings.
     * @return True if valid options are selected, false otherwise.
     */
    bool getSettings();

    /**
     * @brief Prompts the user to select PVP (Player vs Player) settings.
     * @return True if the start button is pressed, false if the right click is performed.
     */
    bool getPvpSettings();

    /**
     * @brief Prompts the user to select PVC (Player vs Computer) settings.
     * @return True if the start button is pressed, false if the right click is performed.
     */
    bool getPvcSettings();

    /**
     * @brief Prompts the user to select CVC (Computer vs Computer) settings.
     * @return True if the start button is pressed, false if the right click is performed.
     */
    bool getCvcSettings();

    /**
     * @brief Processes a mouse click event.
     * @param event The SFML event to process.
     */
    void processMouseClick(sf::Event event);

    /**
     * @brief Processes a left click event.
     * @param event The SFML event to process.
     */
    void processLeftClick(sf::Event);

    /**
     * @brief Selects a piece at a given square.
     * @param sq The square from which to select the piece.
     */
    void selectPieceAt(Squares sq);

    /**
     * @brief Processes a right click event.
     * @param event The SFML event to process.
     */
    void processRightClick(sf::Event);

    /**
     * @brief Moves a piece from a start square to an end square.
     * @param start The starting square of the piece.
     * @param end The ending square of the piece.
     */
    void makeMove(Squares start, Squares end);
};

#endif //GAME_H
