/**
 * @file Game.cpp
 * @author Edward Koch
 * @brief Implements the Game class managing the main game loop, menus, and turn handling.
 *
 * Revision History:
 * - E. Koch | 03/07/23 | Initial Creation of Game class
 */
#include "core/ChessTypes.h"

#include "tests/PerfTest.h"

#include <iostream>

#include "Board.h"
#include "ui/ChessGraphics.h"
#include "Game.h"
#include "core/Logger.h"
#include "core/Move.h"

/**
 * @brief Default constructor for the Game class.
 */
Game::Game()
    : board(new Board(Chess::startingFen)),
      mode(CVC),
      human(WHITE), 
      whiteAI(WHITE, 5),
      blackAI(BLACK, 5),
      whiteAIEnabled(false),
      blackAIEnabled(false),
      whiteAIDepth(1),
      blackAIDepth(1),
      result(IN_PROGRESS),
      currentMoves(),
      selectedSquare(INVALID),
      drawer(new ChessGraphics())
{

}

/**
 * @brief Default destructor for the Game class.
 */
Game::~Game()
{

}

/**
 * @brief Sets the FEN (Forsyth-Edwards Notation) string for the board.
 * @param fen The FEN string representing the board state.
 */
void Game::setFen(const char* fen)
{
    delete board;
    board = new Board(fen);
}

/**
 * @brief Starts the game loop, drawing the board and handling turns/move making.
 */
void Game::play()
{
    sf::RenderWindow* window = drawer->getWindow();
    drawer->drawGame(board, selectedSquare);

    if (!getSettings())
    {
        return;
    }

    // Draw the game initialy
    drawer->drawGame(board, selectedSquare);

    while (window->isOpen())
    {
        sf::Event event;
        while (window->pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window->close();
            }
            // Get Human input for moves
            else if (event.type == sf::Event::MouseButtonPressed)
            {
                processMouseClick(event);
                // Update the GUI after interaction
                drawer->drawGame(board, selectedSquare);
            }
            // If not Mouse Pressed or window exited
            else
            {
                // Exit the Event Loop
                break;
            }
        }

        // Handle White AI Turn
        if (board->fen.activeColor == WHITE && whiteAIEnabled && result == IN_PROGRESS)
        {
            // Display a 'Thinking' symbol so we know the AI is thinking
            Logger::log("White AI is Thinking...\n");

            // Get the Best AI move 
            board->makeMove(whiteAI.getBestMove(board, WHITE));
            result = board->getGameStatus();
            if (result != IN_PROGRESS)
            {
                Logger::log("%s!\n", Chess::EndgameChars[result]);
                board->printMoveHistory(true);
                board->printMoveHistory(false);
                Logger::log("%s\n", board->getFenString());
            }
        }
        // Handle Black AI Turn
        else if (board->fen.activeColor == BLACK && blackAIEnabled && result == IN_PROGRESS)
        {
            // Display a 'Thinking' symbol so we know the AI is thinking
            Logger::log("Black AI is Thinking...\n");

            // Get the Best AI move
            board->makeMove(blackAI.getBestMove(board, BLACK));
            result = board->getGameStatus();
            if (result != IN_PROGRESS)
            {
                Logger::log("%s!\n", Chess::EndgameChars[result]);
                board->printMoveHistory(true); 
                board->printMoveHistory(false);
                Logger::log("%s\n", board->getFenString());
            }
        }

        // Update the GUI after each frame
        drawer->drawGame(board, selectedSquare);
    }
}

/**
 * @brief Prompts the user to select game settings from the main menu.
 * @return True when a mode setup completes or if the window closes, false otherwise.
 */
bool Game::getSettings()
{
    enum Menus
    {
        MODE_SELECT,
        COLOR_SELECT
    };
    (void)MODE_SELECT;
    (void)COLOR_SELECT;

    sf::RenderWindow* window = drawer->getWindow();

    while (window->isOpen())
    {
        drawer->drawMainMenu();

        sf::Event event;
        while (window->pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window->close();
            }
            // Get Human input for moves
            else if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left)
            {
                // Get the Square that was clicked on
                Squares sq = drawer->mouseToSquare(event);
                // Map clicked rank row to the corresponding main menu option
                switch (sq / Chess::NumRanks)
                {
                // Human vs Human (rank row 3)
                case 3:
                    mode = PVP;
                    if (getPvpSettings())
                    {
                        return true;
                    }
                    break;

                    // Human vs Computer (rank row 4)
                case 4:
                    mode = PVC;
                    if (getPvcSettings())
                    {
                        return true;
                    }
                    break;

                    // Computer vs Computer (rank row 5)
                case 5:
                    mode = CVC;
                    if (getCvcSettings())
                    {
                        return true;
                    }
                    break;

                    // Run Perft Tests (rank row 6)
                case 6:
                    std::cout << "Running performance tests (Perft) from GUI menu...\n";
                    PerfTest::runAllPerft();
                    break;

                default:
                    break;
                }
            }
        }
    }
    return true;
}

/**
 * @brief Configures settings for PVP (Player vs Player) mode by disabling both AIs.
 * @return Always returns true.
 */
bool Game::getPvpSettings()
{
    // Disable both AI engines so both sides are controlled via GUI clicks
    whiteAIEnabled = false;
    blackAIEnabled = false;

    return true;
}

/**
 * @brief Prompts the user to select PVC (Player vs Computer) settings.
 * @return True if the start button is clicked, false on right-click or window close.
 */
bool Game::getPvcSettings()
{
    int aiStrength = 1;
    int aiModifier = 1;
    whiteAIEnabled = false;
    blackAIEnabled = true;

    blackAIDepth = aiStrength + aiModifier;

    sf::RenderWindow* window = drawer->getWindow();
    while (window->isOpen())
    {
        drawer->drawPvcMenu(human, aiStrength);

        sf::Event event;
        while (window->pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window->close();
            }
            else if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Right)
            {
                // Go back to main menu
                return false;
            }
            // Get Left Click Input
            else if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left)
            {
                // Get the Square that was clicked on
                Squares sq = drawer->mouseToSquare(event);

                // Get the Color for the Human
                if (sq / Chess::NumRanks == 3)
                {
                    if (sq % Chess::NumFiles == 3)
                    {
                        human = WHITE;
                    }
                    else if (sq % Chess::NumFiles == 4)
                    {
                        human = BLACK;
                    }
                }
                // Get the AI Strength
                else if (sq / Chess::NumRanks == 5)
                {
                    int file = sq % Chess::NumFiles;
                    if (file >= 1 && file <= 6)
                    {
                        aiStrength = file;
                    }

                }
                // Start the Game
                else if (sq / Chess::NumRanks == 6 &&
                         (sq % Chess::NumFiles == 3 ||
                          sq % Chess::NumFiles == 4))
                {
                    // If the color is black, flip the board

                    if (human == WHITE)
                    {
                        whiteAIEnabled = false;
                        blackAIEnabled = true;

                        blackAIDepth = aiStrength;
                        blackAI.setDepth(blackAIDepth + aiModifier);
                    }
                    else
                    {
                        whiteAIEnabled = true;
                        blackAIEnabled = false;

                        whiteAIDepth = aiStrength;
                        whiteAI.setDepth(whiteAIDepth + aiModifier);
                    }

                    return true;
                }
            }
        }
    }

    return false;
}

/**
 * @brief Prompts the user to select CVC (Computer vs Computer) settings.
 * @return True if the start button is clicked, false on right-click or window close.
 */
bool Game::getCvcSettings()
{
    int aiModifier = 1;
    whiteAIEnabled = true;
    blackAIEnabled = true;

    sf::RenderWindow* window = drawer->getWindow();
    while (window->isOpen())
    {
        drawer->drawCvcMenu(whiteAIDepth, blackAIDepth);

        sf::Event event;
        while (window->pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window->close();
            }
            else if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Right)
            {
                // Go back to main menu
                return false;
            }
            else if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left)
            {
                // Get the Square that was clicked on
                Squares sq = drawer->mouseToSquare(event);

                // Get the White AI Strength
                if (sq / Chess::NumRanks == 2)
                {
                    int file = sq % Chess::NumFiles;
                    if (file >= 1 && file <= 6)
                    {
                        whiteAIDepth = file;
                    }
                }
                // Get the Black AI Strength
                else if (sq / Chess::NumRanks == 4)
                {
                    int file = sq % Chess::NumFiles;
                    if (file >= 1 && file <= 6)
                    {
                        blackAIDepth = file;
                    }

                }
                // Start the Game
                else if (sq / Chess::NumRanks == 6 &&
                    (sq % Chess::NumFiles == 3 ||
                        sq % Chess::NumFiles == 4))
                {
                    whiteAI.setDepth(whiteAIDepth + aiModifier);
                    blackAI.setDepth(blackAIDepth + aiModifier);
                    return true;
                }

            }
        }
    }

    return false;
}

/**
 * @brief Processes a mouse click event and dispatches left or right click handlers.
 * @param event The SFML event to process.
 */
void Game::processMouseClick(sf::Event event)
{
    // Handle Left Clicks to select pieces and moves
    if (event.mouseButton.button == sf::Mouse::Left)
    {
        processLeftClick(event);
    }
    else if (event.mouseButton.button == sf::Mouse::Right)
    {
        processRightClick(event);
    }

    return;
}

/**
 * @brief Processes a left click event for piece selection and move execution.
 * @param event The SFML event to process.
 */
void Game::processLeftClick(sf::Event event)
{
    // Get the Square that was clicked on
    Squares sq = drawer->mouseToSquare(event);

    // If there is a current square selected
    if (selectedSquare != INVALID)
    {
        // Check if the mouse click is in the set of moves for selectedSquare
        bool isLegalTarget = false;
        if (currentMoves != 0)
        {
            for (const Move& m : *currentMoves)
            {
                if (m.start == selectedSquare && m.end == sq)
                {
                    isLegalTarget = true;
                    break;
                }
            }
        }

        if (isLegalTarget)
        {
            // Make the move
            makeMove(selectedSquare, sq);
            result = board->getGameStatus();
            if (result != IN_PROGRESS)
            {
                Logger::log("%s!\n", Chess::EndgameChars[result]);
                board->printMoveHistory(true);
                board->printMoveHistory(false);
                Logger::log("%s\n", board->getFenString());
            }
            selectedSquare = INVALID;
            currentMoves = 0;
        }
        else
        {
            // Select the piece on that square
            selectPieceAt(sq);
        }
    }
    // If there is no piece selected currently
    else
    {
        // Select the piece at that square
        selectPieceAt(sq);
    }
}

/**
 * @brief Selects a piece at a given square if it belongs to the active color.
 * @param sq The square from which to select the piece.
 */
void Game::selectPieceAt(Squares sq)
{
    // Only allow selecting non-empty squares occupied by the side to move
    if (!board->isSquareEmpty(sq) && board->getPieceColorAt(sq) == board->fen.activeColor)
    {
        selectedSquare = sq;
        currentMoves = board->getAllMoves(board->fen.activeColor);
    }
    else
    {
        selectedSquare = INVALID;
        currentMoves = 0;
    }
}

/**
 * @brief Processes a right click event to undo two plies and clear selection.
 * @param event The SFML event to process.
 */
void Game::processRightClick(sf::Event event)
{
    (void)event;
    // Undo 2 Moves so that it is the Humans Turn again
    board->undoMove();
    board->undoMove();
    result = board->getGameStatus();
    if (result != IN_PROGRESS)
    {
        Logger::log("%s!\n", Chess::EndgameChars[result]);
    }

    if (selectedSquare != INVALID)
    {
        selectedSquare = INVALID;
        currentMoves = 0;
    }
}

/**
 * @brief Finds and executes the matching legal move from start to end on the board.
 * @param start The starting square of the piece.
 * @param end The ending square of the piece.
 */
void Game::makeMove(Squares start, Squares square)
{
    char pawnPromotion = '\0';
    char pieceChar = board->getPieceCharAt(start);
    // Handle Pawn promotion
    if (pieceChar == 'P' &&
        square >= A8 && square <= H8)
    {
        pawnPromotion = drawer->getPawnPromotionOption(board->fen.activeColor);
    }
    else if (pieceChar == 'p' &&
        square >= A1 && square <= H1)
    {
        pawnPromotion = static_cast<char>(tolower(drawer->getPawnPromotionOption(board->fen.activeColor)));
    }  

    // Find the Move in the Move vector
    Move move;
    move.pieceMoved = board->getPieceTypeAt(start);
    move.colorMoved = board->getPieceColorAt(start);
    move.start = start;
    move.end = square;
    move.targetPromotion = pawnPromotion;

    mvVector* moves = board->getAllMoves(move.colorMoved);
    mvVector::iterator it = std::find(moves->begin(), moves->end(), move);
    if (it != moves->end())
    {
        board->makeMove(*it);
        board->getMoveHistory()->back().printMove(true);
    }
}
