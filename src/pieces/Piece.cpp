/**
 * @file Piece.cpp
 * @author Edward Koch
 * @brief Implements the Piece base class for piece state, pin tracking, and move validation.
 *
 * Revision History:
 * - E. Koch | 03/04/23 | Initial Creation of Piece class
 */
#include <cctype>

#include "core/Logger.h"
#include "Piece.h"

/**
 * @brief Constructs a Piece with its character identifier, color, and starting square.
 * @param idIn Base character identifier for the piece type.
 * @param colorIn Piece color (WHITE or BLACK).
 * @param posIn Initial board square position.
 */
Piece::Piece(char idIn, Colors colorIn, Squares posIn)
    : type(NUM_PIECES),
      color(colorIn),
      hasMoved(false),
      position(posIn),
      moves(),
      protecting(),
      pinnedPath()
{
    if (color == WHITE)
    {
        charId = static_cast<char>(toupper(idIn));
    }
    else
    {
        charId = static_cast<char>(tolower(idIn));
    }
}

// Default Destructor removed (using = default in header)


/**
 * @brief Gets the character representation of this piece (uppercase for White, lowercase for Black).
 * @return Character identifier of this piece.
 */
char Piece::getCharId()
{
    return charId;
}

/**
 * @brief Gets the piece type enum value.
 * @return PieceTypes enum value for this piece.
 */
PieceTypes Piece::getType()
{
    return type;
}

/**
 * @brief Gets the color of this piece.
 * @return Colors enum value (WHITE or BLACK).
 */
Colors Piece::getColor()
{
    return color;
}

/**
 * @brief Gets the current board square of this piece.
 * @return Squares position of this piece.
 */
Squares Piece::getPos()
{
    return position;
}

/**
 * @brief Sets the hasMoved flag (used when undoing moves).
 * @param moved True if the piece has previously moved, false otherwise.
 */
void Piece::setHasMoved(bool moved)
{
    hasMoved = moved;
}

/**
 * @brief Gets a pointer to the vector of generated moves for this piece.
 * @return Pointer to this piece's mvVector of moves.
 */
mvVector* Piece::getMoves()
{
    return &moves;
}

/**
 * @brief Checks whether a target square appears as an ending square in this piece's moves.
 * @param sq Target square to check.
 * @return True if sq is a valid ending square for this piece, false otherwise.
 */
bool Piece::isSquareInMoves(Squares sq)
{
    mvVector::iterator it = moves.begin();
    for (it = moves.begin(); it != moves.end(); ++it)
    {
        if (it->end == sq)
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Gets a pointer to the vector of squares protected by this piece.
 * @return Pointer to this piece's sqVector of protected squares.
 */
sqVector* Piece::getProtecting()
{
    return &protecting;
}

/**
 * @brief Sets the pinned ray path restricting this piece's movement.
 * @param pinPath Vector of squares along the pin ray.
 */
void Piece::setPin(sqVector pinPath)
{
    pinnedPath = pinPath;
}

/**
 * @brief Clears the pinned ray path for this piece between moves.
 */
void Piece::clearPin()
{
    pinnedPath.clear();
}

/**
 * @brief Updates this piece's position to a new square and marks it as moved.
 * @param newPos Destination square for the piece.
 */
void Piece::makeMove(Squares newPos)
{
    // Update Position
    position = newPos;
    hasMoved = true;
}

/**
 * @brief Logs all generated destination squares for this piece.
 */
void Piece::printMoves()
{

    Logger::log("%c at %s: ", charId, Chess::SquareChars[position]);
    mvVector::iterator it = moves.begin();
    for (it; it != moves.end(); ++it)
    {
        Logger::log("%s ", Chess::SquareChars[it->end]);
    }
    Logger::log("\n");
}

/**
 * @brief Logs detailed internal state of this piece for debugging.
 */
void Piece::printPiece()
{
    Logger::enable();
    Logger::log("CharID: %c\n", charId);
    Logger::log("Type: %i\n", type);
    Logger::log("Color: %i\n", color);
    Logger::log("HasMoved: %i\n", hasMoved);
    Logger::log("Position: %s\n", Chess::SquareChars[position]);
    Logger::restore();
}

/**
 * @brief Checks whether a candidate move respects pins and resolves any active checks.
 * @param board Pointer to the current Board state.
 * @param potentialMove Destination square to validate.
 * @return True if the move is legal, false otherwise.
 */
bool Piece::isLegalMove(Board* board, Squares potentialMove)
{
    // Check if this piece is pinned
    if (!pinnedPath.empty())
    {
        // Search for the potential move in the pinnedPath
        sqVector::iterator it = std::find(pinnedPath.begin(), pinnedPath.end(), potentialMove);

        // If a potential move will take this piece out of the pinned path, the king would then be in check
        // This is an illegal move
        if (it == pinnedPath.end())
        {
            return false;
        }
    }

    // Check if the king is in Check
    std::vector<sqVector>* checkPaths = board->getCheckPaths(color);

    if (!checkPaths->empty())
    {
        // Check for enPassant removal of check
        // If an enemy pawn moved forward 2 to check the king, 
        // allow en passant, even though the en passant square is not in the check path
        if (type == PAWN &&
            potentialMove == board->getFen()->enPassantTarget)
        {
            // Iterate through all possible check paths
            std::vector<sqVector>::iterator it = checkPaths->begin();

            for (it; it != checkPaths->end(); ++it)
            {
                // Check if the En Passant Target is the piece checking the king
                if (abs(it->front() - potentialMove) == Chess::NumFiles)
                {
                    return true;
                }
            }
        }

        // Iterate through all possible check paths
        std::vector<sqVector>::iterator it = checkPaths->begin();

        for (it; it != checkPaths->end(); ++it)
        {
            // Check if a potential move will block check
            sqVector::iterator jt = std::find(it->begin(), it->end(), potentialMove);
            if (jt == it->end())
            {
                // If there is a check path that this move woud not block, return false
                return false;
            }
        }
    }


    return true;
}

/**
 * @brief Creates a Move object for the given destination square and appends it to moves.
 * @param potentialMove Destination square index.
 */
void Piece::addMove(int potentialMove)
{
    Move move;

    move.pieceMoved = this;
    move.start = position;
    move.end = (Squares)potentialMove;

    moves.push_back(move);
}
