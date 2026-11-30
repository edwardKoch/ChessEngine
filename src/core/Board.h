//-------------------------------------------------------
//
// File: Board.h
// Author: Edward Koch
// Description: Holds the declaration of the Board Class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    03/03/23    Initial Creation of Board class
//-------------------------------------------------------
#ifndef BOARD_H
#define BOARD_H

#include <vector>

#include "core/ChessTypes.h"
#include "core/Fen.h"
#include "core/Move.h"

#include "core/Bitboard.h"
#include "core/Attacks.h"
#include "core/MoveList.h"

class Board
{
public:
    // @purpose: Construct and initalize all pieces on the board
    // @parameters: string fen that holds a fen position of a board
    // @return: None
    Board(const char *fen = Chess::startingFen);

    // Default Destructor
    ~Board();

    // @purpose: Construct and initalize all pieces on the board
    // @parameters: None
    // @return: None
    void initializeBoard();

    // @purpose: prints the current state of the board to the console
    // @parameters: None
    // @return: None
    void printBoardToConsole();

    // @purpose: prints the possible moves of all pieces
    // @parameters: Colors turn - which color is moving
    // @return: None
    void printAllMoves(Colors turn);

    // @purpose: Prints the move history of the game
    // @parameters: If there should be a newline after every move
    // @return: None
    void printMoveHistory(bool newline);

    // @purpose: Updates the FEN given the game state
    // @parameters: None
    // @return: None
    void calculateFen();

    // @purpose: Returns the FEN object of the game state
    // @parameters: None
    // @return: Fen* FEN representation
    Fen *getFen();

    // @purpose: Returns the status of the game
    // @parameters: None
    // @return: GameResults status
    GameResults getGameStatus();

    // @purpose: Generates the FEN.piecePlacement representation of the Board
    // @parameters: None
    // @return: const char* FEN representation
    const char *getPiecePlacement();

    // @purpose: Gets the Fen Representation of the board state
    // @parameters: None
    // @return: const char* char representation
    const char *getFenString();

    // @purpose: Gets the 64-length character array that represents the board state
    // @parameters: None
    // @return: const char* char representation
    const char *getCharBoard();

    // @purpose: Generates a 64-length character array that represents the board state
    // @parameters: None
    // @return: const char* char representation
    void setCharBoard();

    // @purpose: Tells the board that a king is in check from a piece
    // @parameters: Path from checker to king, color of king
    // @return: None
    void addCheckPath(sqVector checkPath, Colors king);

    // @purpose: Gets all of the check paths from an enemy to a king
    // @parameters: Color of king
    // @return: vector of paths from which the king is in check
    std::vector<sqVector> *getCheckPaths(Colors king);

    // @purpose: Calculates all moves of all pieces of one color
    // @parameters: Color of the pieces to calculate moves for
    // @return: None
    void calculateAllMoves(Colors pieceColor);

    // @purpose: Get all moves of all pieces of one color
    // @parameters: Color of the pieces to calculate moves for
    // @return: vector of all moves that the color can move to
    mvVector *getAllMoves(Colors pieceColor);

    // @purpose: Get the move hisotry for the game
    // @parameters: None
    // @return: Vector of moves that have been played
    mvVector *getMoveHistory();

    // @purpose: Get all squares that one piece is protecting
    // @parameters: Color of the pieces to calculate moves for
    // @return: vector of all squares that the color can move to
    sqVector *getAllProtected(Colors pieceColor);

    // @purpose: Moves a piece from one square to another
    // @parameters: Move object with all move information
    // @return: None
    void makeMove(Move move);

    // @purpose: Un-makes the last move
    // @parameters: None
    // @return: None
    void undoMove();

    // @purpose: Checks if the game is over
    // @parameters: None
    // @return: Enumeration of game ends
    GameResults checkEndgame();

    // @purpose: Clones the current board state using FEN / state copy for thread isolation
    // @parameters: None
    // @return: A new board object representing the exact state
    Board *clone();
    // ----- Inline Bitboard Query Helpers -----

    // @purpose: Returns a bitboard with bits set for every occupied square (both colors).
    // @return: Bitboard - union of white and black color bitboards
    inline Bitboard getOccupied() const { return colorBB[WHITE] | colorBB[BLACK]; }

    // @purpose: Returns a bitboard with bits set for every square occupied by pieces of color 'c'.
    // @parameters: c - WHITE or BLACK
    // @return: Bitboard of all squares occupied by color 'c'
    inline Bitboard getOccupied(Colors c) const { return colorBB[c]; }

    // @purpose: Returns the piece type occupying square 'sq', or NUM_PIECES if empty.
    // @parameters: sq - the square to query
    // @return: PieceTypes - type of piece on the square, or NUM_PIECES if vacant
    PieceTypes getPieceTypeAt(Squares sq) const;

    // @purpose: Returns the color of the piece occupying square 'sq'.
    //           Undefined behaviour if the square is empty; check isSquareEmpty first.
    // @parameters: sq - the square to query
    // @return: Colors - WHITE or BLACK
    Colors getPieceColorAt(Squares sq) const;

    // @purpose: Returns the FEN character for the piece on 'sq' (e.g. 'K', 'q', 'P').
    //           Returns '-' if the square is empty.
    //           Uppercase = White piece, lowercase = Black piece.
    // @parameters: sq - the square to query
    // @return: char - piece character or '-'
    char getPieceCharAt(Squares sq) const;

    // @purpose: Returns true if no piece occupies square 'sq'.
    // @parameters: sq - the square to query
    // @return: bool - true when the square is empty
    bool isSquareEmpty(Squares sq) const;

    // ----- Attack and Check Query Declarations -----

    // @purpose: Returns true if square 'sq' is attacked by any piece of color 'byColor'.
    //           Uses bitboard attack lookups for all piece types simultaneously.
    // @parameters: sq      - the square to test
    //              byColor - the attacking color (WHITE or BLACK)
    // @return: bool - true if 'sq' is attacked by 'byColor'
    bool isSquareAttacked(Squares sq, Colors byColor) const;

    // @purpose: Returns true if the king of 'color' is currently in check.
    //           Locates the king square, then checks if it is attacked by the enemy.
    // @parameters: color - the color of the king to test (WHITE or BLACK)
    // @return: bool - true if the king is in check
    bool isInCheck(Colors color) const;

    // @purpose: Returns the square index of the king belonging to 'color'.
    //           Returns INVALID if no king is found (should not occur in a valid position).
    // @parameters: color - WHITE or BLACK
    // @return: Squares - square index of the king, or INVALID
    Squares getKingSquare(Colors color) const;

    // ----- Bitboard Move Generation -----

    // @purpose: Generates all pseudo-legal moves for 'color' into 'moveList'.
    //           Pseudo-legal moves are moves that are geometrically correct but may
    //           leave the king in check. Use generateLegalMoves for fully validated moves.
    //           This function is const because it does not modify board state.
    // @parameters: moveList - [out] MoveList to populate with pseudo-legal moves
    //              color    - the side whose moves to generate (WHITE or BLACK)
    // @return: None
    void generatePseudoLegalMoves(MoveList& moveList, Colors color) const;

    // @purpose: Generates all fully legal moves for 'color' into 'moveList'.
    //           Internally generates pseudo-legal moves and filters out those that
    //           leave the king in check by temporarily applying and reverting each move.
    // @parameters: moveList - [out] MoveList to populate with legal moves
    //              color    - the side whose moves to generate (WHITE or BLACK)
    // @return: None
    void generateLegalMoves(MoveList& moveList, Colors color);

private:
    // Allow a chess Game object to access the board directly
    friend class Game;

    // 64-element character array representing board state; updated by setCharBoard()
    // Index 0 = A8, index 63 = H1. Uppercase = white piece, lowercase = black.
    char *charBoard;

    // FEN object storing the full game state (active color, castling, en passant, clocks)
    Fen fen;

    // Current Zobrist hash of the board position (used for TT lookup and repetition)
    uint64_t zobristKey;

    // Current game result (IN_PROGRESS until a terminal condition is detected)
    GameResults gameStatus;

    // Ordered list of all moves played since the board was constructed
    mvVector moveHistory;

    // All currently legal moves for white (recalculated each turn)
    mvVector whiteMoves;

    // ----- Bitboard State Representation -----
    // pieceBB[type]  - bitboard with one bit set per square occupied by that piece type
    Bitboard pieceBB[NUM_PIECES]; // Indexed as: PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING
    // colorBB[color] - bitboard with one bit set per square occupied by that color's pieces
    Bitboard colorBB[2];          // Indexed as: WHITE (0), BLACK (1)

    // Stack of saved StateInfo structs, one pushed per makeMove and popped per undoMove
    std::vector<StateInfo> stateHistory;

    // The board's active state (castling rights, ep square, fifty-move clock, etc.)
    StateInfo currentState;

    // All currently legal moves for black (recalculated each turn)
    mvVector blackMoves;

    // Holds all the squares that a given color is protecting
    sqVector whiteProtecting;
    sqVector blackProtecting;

    // Holds The paths from a checker to a king
    std::vector<sqVector> whiteCheckPaths;
    std::vector<sqVector> blackCheckPaths;

    // @purpose: Moves a piece from one square to another
    // @parameters: Square start position, Square end position
    // @return: None
    void movePiece(Squares start, Squares end);

    // @purpose: Handle all En Passant Actions
    // @parameters: Move object to update
    // @return: None
    void checkEnPassant(Move *move);

    // @purpose: Handle all Castling Actions
    // @parameters: Move object to update
    // @return: None
    void checkCastling(Move *move);

    // @purpose: Promotes a Pawn that reaches the end of the board
    // @parameters: Move object to update
    // @return: None
    void promotePawn(Move *move);

    // @purpose: Clears the check conditions and pinnedPath from all pieces
    // @parameters: None
    // @return: None
    void clearAllConditions();

    // @purpose: Processes all Endgame functionality
    // @parameters: None
    // @return: None
    void processEndgame();

    // @purpose: Synchronizes pieceBB, colorBB, and currentState from legacy board[64] and fen
    void syncBitboardsFromBoard();
};

#endif // BOARD_H
