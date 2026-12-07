/**
 * @file ChessGraphics.h
 * @author Edward Koch
 * @brief Declares the ChessGraphics class for SFML window rendering, menus, and piece sprites.
 *
 * Revision History:
 * - E. Koch | 03/07/23 | Initial Creation of ChessGraphics class
 */
#ifndef CHESS_GRAPHICS_H
#define CHESS_GRAPHICS_H

#include <SFML/Graphics.hpp>

#include "core/ChessTypes.h"

// Forward Declarations
class Board;

class ChessGraphics
{
public:
    /**
     * @brief Constructs the ChessGraphics driver, creates the SFML window, and loads assets.
     */
    ChessGraphics();

    /**
     * @brief Destroys the ChessGraphics object.
     */
    ~ChessGraphics();

    /**
     * @brief Gets a pointer to the SFML render window for event polling.
     * @return Pointer to the active sf::RenderWindow.
     */
    sf::RenderWindow* getWindow() { return window; }

    /**
     * @brief Converts mouse click coordinates from an SFML event into a board square.
     * @param event SFML mouse button event containing click coordinates.
     * @return Board square index under the cursor.
     */
    Squares mouseToSquare(sf::Event event);

    /**
     * @brief Converts a board square index into top-left window pixel coordinates.
     * @param sq Board square index to convert.
     * @return Top-left pixel position of the square in the render window.
     */
    sf::Vector2f squareToMouse(Squares sq);

    /**
     * @brief Renders the chess board, highlights, rank/file markings, and pieces.
     * @param board Pointer to the current Board state.
     * @param selectedSquare Currently selected square, or INVALID if none.
     */
    void drawGame(Board* board, Squares selectedSquare);

    /**
     * @brief Renders the main menu screen with game mode and Perft options.
     */
    void drawMainMenu();

    /**
     * @brief Renders the Player vs Computer configuration menu.
     * @param human Currently selected color for the human player.
     * @param depth Currently selected AI search strength level.
     */
    void drawPvcMenu(Colors human, int depth);

    /**
     * @brief Renders the Computer vs Computer configuration menu.
     * @param whiteDepth Currently selected strength level for the White AI.
     * @param blackDepth Currently selected strength level for the Black AI.
     */
    void drawCvcMenu(int whiteDepth, int blackDepth);

    /**
     * @brief Displays a modal promotion picker and blocks until the user selects a piece.
     * @param color Color of the promoting pawn.
     * @return Uppercase character ('Q', 'R', 'B', or 'N') of the chosen promotion piece.
     */
    char getPawnPromotionOption(Colors color);

private:

    // Holds a window object to draw on
    sf::RenderWindow* window;
    sf::Font font;
    int titleFontSize;
    int wordFontSize;

    // Holds the board squares to draw
    sf::RectangleShape squares[Chess::NumSquares];
    sf::RectangleShape highlightSquares[Chess::NumSquares];
    sf::Text rankMarks[Chess::NumRanks];
    sf::Text fileMarks[Chess::NumFiles];

    // Holds all of the Piece images
    sf::Texture whiteKing;
    sf::Texture blackKing;
    sf::Texture whiteQueen;
    sf::Texture blackQueen;
    sf::Texture whiteRook;
    sf::Texture blackRook;
    sf::Texture whiteBishop;
    sf::Texture blackBishop;
    sf::Texture whiteKnight;
    sf::Texture blackKnight;
    sf::Texture whitePawn;
    sf::Texture blackPawn;

    sf::Sprite* pieceSprites[Chess::NumSquares];

    // Holds the size of the window and squares
    const int windowSize;
    const float squareSize;

    /**
     * @brief Initializes the 64 board and highlight rectangle shapes.
     */
    void prepareBoard();

    /**
     * @brief Loads piece textures from disk and initializes square sprite positions.
     */
    void preparePieces();

    /**
     * @brief Draws all 64 chess board squares to the window.
     */
    void drawBoard();

    /**
     * @brief Draws the rank ('8'..'1') and file ('A'..'H') labels on the board edges.
     */
    void drawMarkings();

    /**
     * @brief Draws all piece sprites according to the character board array.
     * @param board 64-element character array representing piece placement.
     */
    void drawPieces(const char* board);

    /**
     * @brief Draws highlights for the last move, checked king, selected square, and legal targets.
     * @param board Pointer to the current Board state.
     * @param selectedSquare Currently selected square, or INVALID if none.
     */
    void drawHighlights(Board* board, Squares selectedSquare);
};

#endif //CHESS_GRAPHICS_H
