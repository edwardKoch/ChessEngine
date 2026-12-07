/**
 * @file Game.h
 * @author Edward Koch
 * @brief Declares the Game class managing the main game loop, menus, and turn handling.
 *
 * Revision History:
 * - E. Koch | 03/05/23 | Initial Creation of Game class
 */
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
     * @brief Prompts the user to select game settings from the main menu.
     * @return True when a mode setup completes or if the window closes, false otherwise.
     */
    bool getSettings();

    /**
     * @brief Configures settings for PVP (Player vs Player) mode by disabling both AIs.
     * @return Always returns true.
     */
    bool getPvpSettings();

    /**
     * @brief Prompts the user to select PVC (Player vs Computer) settings.
     * @return True if the start button is clicked, false on right-click or window close.
     */
    bool getPvcSettings();

    /**
     * @brief Prompts the user to select CVC (Computer vs Computer) settings.
     * @return True if the start button is clicked, false on right-click or window close.
     */
    bool getCvcSettings();

    /**
     * @brief Processes a mouse click event and dispatches left or right click handlers.
     * @param event The SFML event to process.
     */
    void processMouseClick(sf::Event event);

    /**
     * @brief Processes a left click event for piece selection and move execution.
     * @param event The SFML event to process.
     */
    void processLeftClick(sf::Event);

    /**
     * @brief Selects a piece at a given square if it belongs to the active color.
     * @param sq The square from which to select the piece.
     */
    void selectPieceAt(Squares sq);

    /**
     * @brief Processes a right click event to undo two plies and clear selection.
     * @param event The SFML event to process.
     */
    void processRightClick(sf::Event);

    /**
     * @brief Finds and executes the matching legal move from start to end on the board.
     * @param start The starting square of the piece.
     * @param end The ending square of the piece.
     */
    void makeMove(Squares start, Squares end);
};

#endif //GAME_H
