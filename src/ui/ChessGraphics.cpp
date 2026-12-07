/**
 * @file ChessGraphics.cpp
 * @author Edward Koch
 * @brief Implements the ChessGraphics class for SFML window rendering, menus, and piece sprites.
 *
 * Revision History:
 * - E. Koch | 03/07/23 | Initial Creation of ChessGraphics class
 */
#include "core/Board.h"
#include "ChessGraphics.h"
#include "core/Logger.h"
#include "core/Move.h"

/**
 * @brief Constructs the ChessGraphics driver, creates the SFML window, and loads assets.
 */
ChessGraphics::ChessGraphics()
    : windowSize(800),
      squareSize((float)windowSize / Chess::NumFiles),
      titleFontSize(static_cast<int>(squareSize / 3)),
      wordFontSize(static_cast<int>(squareSize / 4)),
      window(0)
{
    titleFontSize = static_cast<int>(squareSize / 3);
    wordFontSize = static_cast<int>(squareSize / 4);

    // Create the square SFML render window and load UI font
    window = new sf::RenderWindow(sf::VideoMode(windowSize, windowSize), "Chess");
    if (!font.loadFromFile("resources/arial.ttf"))
    {
        Logger::log("YIKES NO FONT\n");
    }

    prepareBoard();
    preparePieces();
}

/**
 * @brief Destroys the ChessGraphics object.
 */
ChessGraphics::~ChessGraphics()
{

}

/**
 * @brief Converts mouse click coordinates from an SFML event into a board square.
 * @param event SFML mouse button event containing click coordinates.
 * @return Board square index under the cursor.
 */
Squares ChessGraphics::mouseToSquare(sf::Event event)
{
    // Map pixel coordinates to 0..7 row/column indices
    int row = static_cast<int>(event.mouseButton.y / squareSize);
    int col = static_cast<int>(event.mouseButton.x / squareSize);

    int square = row * Chess::NumFiles + col;

    return (Squares)square;
}

/**
 * @brief Converts a board square index into top-left window pixel coordinates.
 * @param sq Board square index to convert.
 * @return Top-left pixel position of the square in the render window.
 */
sf::Vector2f ChessGraphics::squareToMouse(Squares sq)
{
    int y = (sq / Chess::NumFiles);
    int x = sq - (y * Chess::NumFiles);

    return sf::Vector2f(x * squareSize, y * squareSize);
}

/**
 * @brief Renders the chess board, highlights, rank/file markings, and pieces.
 * @param board Pointer to the current Board state.
 * @param selectedSquare Currently selected square, or INVALID if none.
 */
void ChessGraphics::drawGame(Board* board, Squares selectedSquare)
{
    // Render back-to-front: squares, highlights, markings, then pieces
    window->clear();
    drawBoard();
    drawHighlights(board, selectedSquare);
    drawMarkings();
    drawPieces(board->getCharBoard());
    window->display();
}

/**
 * @brief Initializes the 64 board and highlight rectangle shapes.
 */
void ChessGraphics::prepareBoard()
{
    // Prepard Board Squares
    sf::Color darkSquare = sf::Color(147, 82, 51);
    sf::Color lightSquare = sf::Color(218, 184, 145);

    float xPos = 0;
    float yPos = 0;
    int rankNum = 1;
    for (int i = 0; i < Chess::NumSquares; ++i)
    {
        if (i > 0)
        {
            if (i % 8 == 0)
            {
                xPos = 0;
                yPos += squareSize;
                rankNum++;
            }
            else
            {
                xPos += squareSize;
            }
        }
        
        // Initialize Game Board
        squares[i] = sf::RectangleShape(sf::Vector2f(squareSize, squareSize));
        squares[i].setPosition(sf::Vector2f(xPos, yPos));
        squares[i].setOutlineColor(sf::Color(0, 0, 0));
        squares[i].setOutlineThickness(1.0f);
        if ((i + rankNum) % 2 == 1)
        {
            squares[i].setFillColor(lightSquare);
        }
        else
        {
            squares[i].setFillColor(darkSquare);
        }

        // Initialize Highlighting Squares
        highlightSquares[i] = sf::RectangleShape(sf::Vector2f(squareSize, squareSize));
        highlightSquares[i].setPosition(sf::Vector2f(xPos, yPos));
        highlightSquares[i].setOutlineColor(sf::Color(0, 0, 0));
        highlightSquares[i].setOutlineThickness(1.0f);
    }
}

/**
 * @brief Loads piece textures from disk and initializes square sprite positions.
 */
void ChessGraphics::preparePieces()
{
    whiteKing.loadFromFile("resources/WhiteKing.png");
    blackKing.loadFromFile("resources/BlackKing.png");
    whiteQueen.loadFromFile("resources/WhiteQueen.png");
    blackQueen.loadFromFile("resources/BlackQueen.png");
    whiteRook.loadFromFile("resources/WhiteRook.png");
    blackRook.loadFromFile("resources/BlackRook.png");
    whiteBishop.loadFromFile("resources/WhiteBishop.png");
    blackBishop.loadFromFile("resources/BlackBishop.png");
    whiteKnight.loadFromFile("resources/WhiteKnight.png");
    blackKnight.loadFromFile("resources/BlackKnight.png");
    whitePawn.loadFromFile("resources/WhitePawn.png");
    blackPawn.loadFromFile("resources/BlackPawn.png");

    // Create all of the Sprites
    float xPos = 0;
    float yPos = 0;
    int rankNum = 1;
    for (int i = 0; i < Chess::NumSquares; ++i)
    {
        if (i > 0)
        {
            if (i % 8 == 0)
            {
                xPos = 0;
                yPos += squareSize;
                rankNum++;
            }
            else
            {
                xPos += squareSize;
            }
        }

        pieceSprites[i] = new sf::Sprite();
        pieceSprites[i]->setPosition(sf::Vector2f(xPos, yPos));
    }
}

/**
 * @brief Draws all 64 chess board squares to the window.
 */
void ChessGraphics::drawBoard()
{

    for (int i = 0; i < Chess::NumSquares; ++i)
    {
        window->draw(squares[i]);
    }
}

/**
 * @brief Draws the rank ('8'..'1') and file ('A'..'H') labels on the board edges.
 */
void ChessGraphics::drawMarkings()
{
    // Draw Rank and File Markings
    int fontSize = 15;

    // reset positions
    float xPos = 0;
    float yPos = 0;

    for (int i = 0; i < Chess::NumRanks; ++i)
    {
        rankMarks[i] = sf::Text(Chess::Rank[i], font, fontSize);
        rankMarks[i].setPosition(sf::Vector2f(xPos, yPos));
        rankMarks[i].setFillColor(sf::Color::Black);
        rankMarks[i].setStyle(sf::Text::Bold);

        yPos += squareSize;

        window->draw(rankMarks[i]);
    }

    // reset positions
    xPos = -static_cast<float>(fontSize);
    yPos = static_cast<float>(windowSize - fontSize);

    for (int i = 0; i < Chess::NumFiles; ++i)
    {
        xPos += squareSize;
        fileMarks[i] = sf::Text(Chess::File[i], font, fontSize);
        fileMarks[i].setPosition(sf::Vector2f(xPos, yPos));
        fileMarks[i].setFillColor(sf::Color::Black);
        fileMarks[i].setStyle(sf::Text::Bold);

        window->draw(fileMarks[i]);
    }
}

/**
 * @brief Draws all piece sprites according to the character board array.
 * @param board 64-element character array representing piece placement.
 */
void ChessGraphics::drawPieces(const char* board)
{
    for (int i = 0; i < Chess::NumSquares; ++i)
    {
        switch (board[i])
        {
        case 'r':
            pieceSprites[i]->setTexture(blackRook);
            break;

        case 'R':
            pieceSprites[i]->setTexture(whiteRook);
            break;

        case 'n':
            pieceSprites[i]->setTexture(blackKnight);
            break;

        case 'N':
            pieceSprites[i]->setTexture(whiteKnight);
            break;

        case 'b':
            pieceSprites[i]->setTexture(blackBishop);
            break;

        case 'B':
            pieceSprites[i]->setTexture(whiteBishop);
            break;

        case 'q':
            pieceSprites[i]->setTexture(blackQueen);
            break;

        case 'Q':
            pieceSprites[i]->setTexture(whiteQueen);
            break;

        case 'k':
            pieceSprites[i]->setTexture(blackKing);
            break;

        case 'K':
            pieceSprites[i]->setTexture(whiteKing);
            break;

        case 'p':
            pieceSprites[i]->setTexture(blackPawn);
            break;

        case 'P':
            pieceSprites[i]->setTexture(whitePawn);
            break;

        default:
            continue;
            break;
        }

        sf::Vector2f spriteSize(squareSize, squareSize);

        pieceSprites[i]->setScale(
            spriteSize.x / pieceSprites[i]->getLocalBounds().width,
            spriteSize.y / pieceSprites[i]->getLocalBounds().height);

        window->draw(*pieceSprites[i]);
    }
}

/**
 * @brief Draws highlights for the last move, checked king, selected square, and legal targets.
 * @param board Pointer to the current Board state.
 * @param selectedSquare Currently selected square, or INVALID if none.
 */
void ChessGraphics::drawHighlights(Board* board, Squares selectedSquare)
{
    // Highlight the last move
    mvVector* moveHistory = board->getMoveHistory();
    if (!moveHistory->empty())
    {
        Move lastMove = moveHistory->back();
        sf::Color lastMoveColor = sf::Color(246, 246, 104);
        highlightSquares[lastMove.start].setFillColor(lastMoveColor);
        window->draw(highlightSquares[lastMove.start]);

        highlightSquares[lastMove.end].setFillColor(lastMoveColor);
        window->draw(highlightSquares[lastMove.end]);
    }

    // Draw colors around a checked king
    std::vector<sqVector>* checkPaths = board->getCheckPaths(board->getFen()->activeColor);
    if (!checkPaths->empty())
    {
        sf::Color checkedKing = sf::Color(212, 41, 41);
        sf::Color checkingPiece = sf::Color(255, 150, 150);

        // Iterate through all possible check paths
        std::vector<sqVector>::iterator it = checkPaths->begin();

        for (it; it != checkPaths->end(); ++it)
        {
            highlightSquares[it->front()].setFillColor(checkingPiece);
            window->draw(highlightSquares[it->front()]);

            highlightSquares[it->back()].setFillColor(checkedKing);
            window->draw(highlightSquares[it->back()]);
        }
    }

    // Highlight the selected square, if there is one
    if (selectedSquare == INVALID) return;

    sf::Color currentPieceColor = sf::Color(50, 225, 75);
    highlightSquares[selectedSquare].setFillColor(currentPieceColor);
    window->draw(highlightSquares[selectedSquare]);

    const char* charBoard = board->getCharBoard();
    mvVector* moves = board->getAllMoves(board->getFen()->activeColor);

    // Draw all current moves for the selected square
    if (!moves->empty())
    {
        sf::Color emptySquare = sf::Color(50, 180, 225);
        sf::Color takenSquare = sf::Color(255, 50, 50);

        for (mvVector::iterator it = moves->begin(); it != moves->end(); ++it)
        {
            if (it->start != selectedSquare)
            {
                continue;
            }
            if (charBoard[it->end] == '-')
            {
                highlightSquares[it->end].setFillColor(emptySquare);
            }
            else
            {
                highlightSquares[it->end].setFillColor(takenSquare);
            }
            
            window->draw(highlightSquares[it->end]);
        }
    }
}

/**
 * @brief Displays a modal promotion picker and blocks until the user selects a piece.
 * @param color Color of the promoting pawn.
 * @return Uppercase character ('Q', 'R', 'B', or 'N') of the chosen promotion piece.
 */
char ChessGraphics::getPawnPromotionOption(Colors color)
{
    sf::Color background;
    sf::Texture* queen = 0;
    sf::Texture* rook = 0;
    sf::Texture* bishop = 0;
    sf::Texture* knight = 0;
    Squares displaySquares[4] = {INVALID, INVALID, INVALID, INVALID};

    if (color == WHITE)
    {
        background = sf::Color(0,0,0);
        queen = &whiteQueen;
        rook = &whiteRook;
        bishop = &whiteBishop;
        knight = &whiteKnight;
        displaySquares[0] = C5;
        displaySquares[1] = D5;
        displaySquares[2] = E5;
        displaySquares[3] = F5;
    }
    else
    {
        background = sf::Color(255, 255, 255);
        queen = &blackQueen;
        rook = &blackRook;
        bishop = &blackBishop;
        knight = &blackKnight;
        displaySquares[0] = C4;
        displaySquares[1] = D4;
        displaySquares[2] = E4;
        displaySquares[3] = F4;
    }

    // Draw Background for Selection
    for (int i = 0; i < 4; ++i)
    {
        int index = displaySquares[i];
        highlightSquares[index].setFillColor(background);
        window->draw(highlightSquares[index]);
    }

    // Draw Sprites to Choose From
    int spriteIndex = 0;
    pieceSprites[displaySquares[spriteIndex++]]->setTexture(*queen);
    pieceSprites[displaySquares[spriteIndex++]]->setTexture(*rook);
    pieceSprites[displaySquares[spriteIndex++]]->setTexture(*bishop);
    pieceSprites[displaySquares[spriteIndex++]]->setTexture(*knight);
    
    sf::Vector2f spriteSize(squareSize, squareSize);
    for (int i = 0; i < 4; ++i)
    {
        int index = displaySquares[i];

        pieceSprites[index]->setScale(
            spriteSize.x / pieceSprites[index]->getLocalBounds().width,
            spriteSize.y / pieceSprites[index]->getLocalBounds().height);

        window->draw(*pieceSprites[index]);
    }

    window->display();

    // Get User Selection
    while (window->isOpen())
    {
        sf::Event event;
        while (window->pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
                window->close();

            if (event.type == sf::Event::MouseButtonPressed)
            {
                if (event.mouseButton.button == sf::Mouse::Left)
                {
                    Squares sq = mouseToSquare(event);

                    if (sq == displaySquares[0])
                    {
                        return 'Q';
                    }
                    else if (sq == displaySquares[1])
                    {
                        return 'R';
                    }
                    else if (sq == displaySquares[2])
                    {
                        return 'B';
                    }
                    else if (sq == displaySquares[3])
                    {
                        return 'N';
                    }
                }
            }
        }
    }

    return 'Q';

}

/**
 * @brief Renders the main menu screen with game mode and Perft options.
 */
void ChessGraphics::drawMainMenu()
{
    window->clear();
    //drawBoard(); // DEBUG

    float xPos = 0;
    float yPos = 0;

    // Draw Title
    sf::String titleStr = "Chess!";
    sf::Text title("Chess!", font, titleFontSize);
    xPos = (static_cast<float>(windowSize) / 2.0f) - ((titleStr.getSize() / 2.0f) * title.getCharacterSize()) / 2.0f;
    yPos = squareSize * 2.0f;
    title.setPosition(xPos, yPos);
    window->draw(title);

    // Draw Game Modes

    sf::String pvpStr = "Human vs Human";
    sf::Text pvp(pvpStr, font, wordFontSize);
    xPos = (static_cast<float>(windowSize) / 2.0f) - ((pvpStr.getSize() / 2.0f) * pvp.getCharacterSize()) / 2.0f;
    yPos += squareSize + squareSize / 3.0f;
    pvp.setPosition(xPos, yPos);
    window->draw(pvp);

    sf::String pvcStr = "Human vs Computer";
    sf::Text pvc(pvcStr, font, wordFontSize);
    xPos = (static_cast<float>(windowSize) / 2.0f) - ((pvcStr.getSize() / 2.0f) * pvc.getCharacterSize()) / 2.0f;
    yPos += squareSize;
    pvc.setPosition(xPos, yPos);
    window->draw(pvc);

    sf::String cvcStr = "Computer vs Computer";
    sf::Text cvc(cvcStr, font, wordFontSize);
    xPos = (static_cast<float>(windowSize) / 2.0f) - ((cvcStr.getSize() / 2.0f) * cvc.getCharacterSize()) / 2.0f;
    yPos += squareSize;
    cvc.setPosition(xPos, yPos);
    window->draw(cvc);

    sf::String testStr = "Run Perft Tests (Console)";
    sf::Text test(testStr, font, wordFontSize);
    xPos = (static_cast<float>(windowSize) / 2.0f) - ((testStr.getSize() / 2.0f) * test.getCharacterSize()) / 2.0f;
    yPos += squareSize;
    test.setPosition(xPos, yPos);
    window->draw(test);

    window->display();
}

/**
 * @brief Renders the Player vs Computer configuration menu.
 * @param human Currently selected color for the human player.
 * @param depth Currently selected AI search strength level.
 */
void ChessGraphics::drawPvcMenu(Colors human, int depth)
{
    window->clear();
    //drawBoard(); // DEBUG

    float xPos = 0;
    float yPos = 0;

    // Draw Title
    sf::Text title("Human Color", font, titleFontSize);
    xPos = squareSize * 3.0f;
    yPos = squareSize * 2.0f;
    title.setPosition(xPos, yPos);
    window->draw(title);

    // Draw Color Choice
    sf::Text white("White", font, wordFontSize);
    xPos = squareSize * 3.0f;
    yPos += squareSize + squareSize / 3.0f;
    white.setPosition(xPos, yPos);
    if (human == WHITE)
    {
        white.setOutlineColor(sf::Color::Cyan);
        white.setOutlineThickness(4);
    }
    window->draw(white);

    sf::Text black("Black", font, wordFontSize);
    xPos = squareSize * 4.0f + static_cast<float>(black.getCharacterSize());
    yPos = yPos;
    black.setPosition(xPos, yPos);
    if (human == BLACK)
    {
        black.setOutlineColor(sf::Color::Cyan);
        black.setOutlineThickness(4);
    }
    window->draw(black);

    sf::Text aiStrength("AI Strength", font, wordFontSize);
    xPos = squareSize * 3.5f;
    yPos += squareSize;
    aiStrength.setPosition(xPos, yPos);
    window->draw(aiStrength);

    xPos = squareSize / 2.0f;
    yPos += squareSize;
    // Draw AI Strength Options
    for (int i = 1; i < 7; ++i)
    {
        char strenChar = static_cast<char>('0' + i);
        sf::Text strengthText(strenChar, font, wordFontSize);
        xPos += squareSize;
        if (i == depth)
        {
            strengthText.setOutlineColor(sf::Color::Cyan);
            strengthText.setOutlineThickness(4);
        }
        strengthText.setPosition(xPos, yPos);
        window->draw(strengthText);
    }

    sf::Text start("START", font, wordFontSize);
    xPos = squareSize * 3.6f;
    yPos += squareSize;
    start.setPosition(xPos, yPos);
    window->draw(start);

    window->display();
}

/**
 * @brief Renders the Computer vs Computer configuration menu.
 * @param whiteDepth Currently selected strength level for the White AI.
 * @param blackDepth Currently selected strength level for the Black AI.
 */
void ChessGraphics::drawCvcMenu(int whiteDepth, int blackDepth)
{
    window->clear();
    //drawBoard(); // DEBUG

    float xPos = 0.0f;
    float yPos = 0.0f;

    // White AI Strength Options
    sf::Text whiteAi("White Strength", font, wordFontSize);
    xPos = squareSize * 3.3f;
    yPos += squareSize + squareSize / 3.0f;
    whiteAi.setPosition(xPos, yPos);
    window->draw(whiteAi);

    xPos = squareSize / 2.0f;
    yPos += squareSize;
    // Draw White AI Strength Options
    for (int i = 1; i < 7; ++i)
    {
        char strenChar = static_cast<char>('0' + i);
        sf::Text strengthText(strenChar, font, wordFontSize);
        xPos += squareSize;
        if (i == whiteDepth)
        {
            strengthText.setOutlineColor(sf::Color::Cyan);
            strengthText.setOutlineThickness(4);
        }
        strengthText.setPosition(xPos, yPos);
        window->draw(strengthText);
    }

    // Black AI Strength Options
    sf::Text blackAi("Black Strength", font, wordFontSize);
    xPos = squareSize * 3.3f;
    yPos += squareSize;
    blackAi.setPosition(xPos, yPos);
    window->draw(blackAi);

    xPos = squareSize / 2.0f;
    yPos += squareSize;
    // Draw Black AI Strength Options
    for (int i = 1; i < 7; ++i)
    {
        char strenChar = static_cast<char>('0' + i);
        sf::Text strengthText(strenChar, font, wordFontSize);
        xPos += squareSize;
        if (i == blackDepth)
        {
            strengthText.setOutlineColor(sf::Color::Cyan);
            strengthText.setOutlineThickness(4);
        }
        strengthText.setPosition(xPos, yPos);
        window->draw(strengthText);
    }

    sf::Text start("START", font, wordFontSize);
    xPos = squareSize * 3.6f;
    yPos += squareSize * 2.0f;
    start.setPosition(xPos, yPos);
    window->draw(start);

    window->display();
}
