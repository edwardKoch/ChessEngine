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
    /**
     * @brief Constructs and initializes a Board object from a FEN string.
     * @param fen FEN string representing the initial board state.
     * @note Initializes attack tables, piece bitboards, state variables, calculates initial legal moves, and checks for endgame conditions.
     */
    Board(const char *fen = Chess::startingFen);

    /**
     * @brief Destructor for Board, deallocating the charBoard array buffer.
     * @note Frees dynamically allocated memory assigned to charBoard.
     */
    ~Board();

    /**
     * @brief Initializes attack tables, bitboards, state info, and parses piece placement from the FEN string.
     * @note Called during construction to populate pieceBB and colorBB from the current FEN piece placement string.
     */
    void initializeBoard();

    /**
     * @brief Prints a visual ASCII representation of the current board position to the console logger.
     * @note Iterates through all 64 squares and outputs rank labels, piece characters, and file labels.
     */
    void printBoardToConsole();

    /**
     * @brief Prints all legal moves available to the specified color to the console logger.
     * @param turn Active color (WHITE or BLACK) whose moves are printed.
     * @note Calculates all moves for the specified color and outputs each move string.
     */
    void printAllMoves(Colors turn);

    /**
     * @brief Prints the move history log to the console output.
     * @param newline If true, inserts a newline character after every Black move.
     * @note Temporarily enables logger to output the full history of executed moves.
     */
    void printMoveHistory(bool newline);

    /**
     * @brief Constructs and updates the FEN string from the current bitboard position.
     * @note Converts bitboard piece placement into standard FEN notation stored in the internal Fen object.
     */
    void calculateFen();

    /**
     * @brief Retrieves a pointer to the internal FEN state object.
     * @return Fen* Pointer to the internal FEN object storing game state data.
     * @note Returns mutable pointer to the FEN object for querying active color, castling, and clocks.
     */
    Fen *getFen();

    /**
     * @brief Retrieves the current game status enum value.
     * @return GameResults Returns IN_PROGRESS, WHITE_WIN, BLACK_WIN, DRAW_STALEMATE, DRAW_50MOVES, or DRAW_REPETITION.
     * @note Returns the cached gameStatus member, updated by processEndgame().
     */
    GameResults getGameStatus();

    /**
     * @brief Generates a heap-allocated FEN piece placement string from the bitboard state.
     * @return const char* Pointer to C-string representing FEN piece placement (e.g., "rnbqkbnr/pppppppp/...").
     * @note Caller is responsible for lifetime management if stored outside internal FEN updates.
     */
    const char *getPiecePlacement();

    /**
     * @brief Returns the complete FEN string representing the current board state.
     * @return const char* Pointer to C-string containing complete FEN data.
     * @note Updates internal FEN struct fields (castling, en passant target, clocks) prior to returning string.
     */
    const char *getFenString();

    /**
     * @brief Returns a pointer to the 64-character array representing board square contents.
     * @return const char* Array of 64 characters (A8=0 to H1=63) representing pieces or empty squares.
     * @note Character array is updated by setCharBoard() after move execution.
     */
    const char *getCharBoard();

    /**
     * @brief Populates the internal charBoard array by querying piece characters for all 64 squares.
     * @note Synchronizes 64-element character array with current bitboard piece layout.
     */
    void setCharBoard();

    /**
     * @brief Adds a ray path of square indices responsible for putting the specified king in check.
     * @param checkPath Vector of square indices from checking piece to king.
     * @param king Color of the king currently under check (WHITE or BLACK).
     * @note Appends path vector to whiteCheckPaths or blackCheckPaths.
     */
    void addCheckPath(sqVector checkPath, Colors king);

    /**
     * @brief Returns a pointer to the vector of check paths for the specified king color.
     * @param king Color of the king (WHITE or BLACK).
     * @return std::vector<sqVector>* Pointer to vector containing check ray square paths.
     * @note Used to determine check evasion blocking and capture targets.
     */
    std::vector<sqVector> *getCheckPaths(Colors king);

    /**
     * @brief Calculates and updates all legal moves for the given color, and clears its protected-squares list.
     * @param pieceColor Color of pieces (WHITE or BLACK) to generate moves for.
     * @note Clears previous move and protection vectors, calls generateLegalMoves(), and populates whiteMoves or blackMoves.
     */
    void calculateAllMoves(Colors pieceColor);

    /**
     * @brief Returns a pointer to the vector of all legal moves for the specified color.
     * @param pieceColor Color of pieces (WHITE or BLACK) whose moves are retrieved.
     * @return mvVector* Pointer to vector containing legal Move objects.
     * @note Recalculates moves for the requested color before returning vector pointer.
     */
    mvVector *getAllMoves(Colors pieceColor);

    /**
     * @brief Returns a pointer to the full move history vector.
     * @return mvVector* Pointer to vector of moves executed on this board.
     * @note Preserves chronological sequence of all executed moves.
     */
    mvVector *getMoveHistory();

    /**
     * @brief Returns a pointer to the vector of squares protected by the specified color.
     * @param pieceColor Color of pieces (WHITE or BLACK) whose protected squares are queried.
     * @return sqVector* Pointer to vector of protected square indices.
     * @note Returns whiteProtecting or blackProtecting vector (currently cleared by calculateAllMoves).
     */
    sqVector *getAllProtected(Colors pieceColor);

    /**
     * @brief Executes a move on the board, updating bitboards, state info, active color, and char board.
     * @param move Move object specifying start, end, promotion, castling, or en passant details.
     * @note Pushes previous state to history, handles captures/ep/castling/promotions, updates clocks and FEN active color.
     */
    void makeMove(Move move);

    /**
     * @brief Reverses the most recently executed move, restoring previous board bitboards and state.
     * @note Pops state/move history and cleanly reverts piece movements, captures, castling, and en passant.
     */
    void undoMove();

    /**
     * @brief Evaluates current board position for terminal endgame conditions (checkmate, stalemate, 50-move rule, 3-fold repetition).
     * @return GameResults Result status enum (IN_PROGRESS, WHITE_WIN, BLACK_WIN, DRAW_STALEMATE, DRAW_50MOVES, DRAW_REPETITION).
     * @note Evaluates legal moves for active color and checks repetition/fifty-move clocks.
     */
    GameResults checkEndgame();

    /**
     * @brief Allocates and returns a FEN-based clone of the current board state.
     * @return Board* Heap-allocated pointer to a new Board initialized from getFenString(); caller assumes ownership.
     * @note Used for parallel search thread state isolation; does not copy moveHistory or stateHistory.
     */
    Board *clone();

    // ----- Inline Bitboard Query Helpers -----

    /**
     * @brief Returns a bitboard with bits set for every occupied square on the board (both colors).
     * @return Bitboard Bitwise union of white and black color bitboards.
     * @note Fast query combining colorBB[WHITE] | colorBB[BLACK].
     */
    inline Bitboard getOccupied() const {
        // Combine White and Black occupancy bitboards to represent all occupied squares
        return colorBB[WHITE] | colorBB[BLACK];
    }

    /**
     * @brief Returns a bitboard with bits set for squares occupied by pieces of color 'c'.
     * @param c Color enum (WHITE or BLACK).
     * @return Bitboard Occupancy bitboard for specified color.
     * @note Directly accesses colorBB[c].
     */
    inline Bitboard getOccupied(Colors c) const { return colorBB[c]; }

    /**
     * @brief Returns the type of piece occupying square 'sq', or NUM_PIECES if empty.
     * @param sq Square index (0 = A8, 63 = H1) to query.
     * @return PieceTypes Type of piece present, or NUM_PIECES if vacant.
     * @note Probes piece bitboards after verifying occupancy mask for speed.
     */
    PieceTypes getPieceTypeAt(Squares sq) const;

    /**
     * @brief Returns the color of the piece occupying square 'sq'.
     * @param sq Square index (0 = A8, 63 = H1) to query.
     * @return Colors WHITE or BLACK.
     * @note Precondition: Square must be occupied. Check isSquareEmpty prior to invocation.
     */
    Colors getPieceColorAt(Squares sq) const;

    /**
     * @brief Returns the FEN character representation for the piece on square 'sq'.
     * @param sq Square index (0 = A8, 63 = H1) to query.
     * @return char FEN piece character ('P','N','B','R','Q','K' for White; lowercase for Black; '-' if empty).
     * @note Converts piece type and color into standard FEN notation character.
     */
    char getPieceCharAt(Squares sq) const;

    /**
     * @brief Checks whether square 'sq' is vacant of any piece.
     * @param sq Square index (0 = A8, 63 = H1) to query.
     * @return bool True if square is empty, false otherwise.
     * @note Performs bitwise test against combined board occupancy mask.
     */
    bool isSquareEmpty(Squares sq) const;

    // ----- Attack and Check Query Declarations -----

    /**
     * @brief Determines whether square 'sq' is attacked by any piece of the specified color.
     * @param sq Target square index to test for attack.
     * @param byColor Color of attacking side (WHITE or BLACK).
     * @return bool True if square is attacked by at least one piece of color byColor.
     * @note Performs reverse attack generation from target square against enemy bitboards.
     */
    bool isSquareAttacked(Squares sq, Colors byColor) const;

    /**
     * @brief Checks whether the king of the specified color is currently in check.
     * @param color Color of king to test (WHITE or BLACK).
     * @return bool True if king square is attacked by opposing color, false otherwise.
     * @note Finds king square and invokes isSquareAttacked.
     */
    bool isInCheck(Colors color) const;

    /**
     * @brief Locates the square index of the king belonging to the specified color.
     * @param color Color of king (WHITE or BLACK).
     * @return Squares Square index (0-63) of the king, or INVALID if not found.
     * @note Uses LSB extraction on pieceBB[KING] & colorBB[color].
     */
    Squares getKingSquare(Colors color) const;

    // ----- Bitboard Move Generation -----

    /**
     * @brief Generates all pseudo-legal moves for the specified color into moveList.
     * @param moveList Output MoveList populated with pseudo-legal moves.
     * @param color Side (WHITE or BLACK) whose moves to generate.
     * @note Generates geometrically valid moves including castling and promotions without verifying self-check.
     */
    void generatePseudoLegalMoves(MoveList& moveList, Colors color) const;

    /**
     * @brief Generates all strictly legal moves for the specified color into moveList.
     * @param moveList Output MoveList populated with strictly legal moves.
     * @param color Side (WHITE or BLACK) whose moves to generate.
     * @note Filters pseudo-legal moves by testing whether execution leaves friendly king in check.
     */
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

    /**
     * @brief Moves a piece from one square to another.
     * @param start Starting square index.
     * @param end Destination square index.
     * @note Legacy private declaration with no implementation in Board.cpp.
     */
    void movePiece(Squares start, Squares end);

    /**
     * @brief Handles en passant move validation and state updates.
     * @param move Pointer to Move object to inspect or update.
     * @note Legacy private declaration with no implementation in Board.cpp.
     */
    void checkEnPassant(Move *move);

    /**
     * @brief Handles castling move validation and rook relocation.
     * @param move Pointer to Move object to inspect or update.
     * @note Legacy private declaration with no implementation in Board.cpp.
     */
    void checkCastling(Move *move);

    /**
     * @brief Promotes a pawn that reaches the back rank.
     * @param move Pointer to Move object to inspect or update.
     * @note Legacy private declaration with no implementation in Board.cpp.
     */
    void promotePawn(Move *move);

    /**
     * @brief Clears check conditions and pinned paths from all pieces.
     * @note Legacy private declaration with no implementation in Board.cpp.
     */
    void clearAllConditions();

    /**
     * @brief Processes all Endgame functionality and updates game status.
     * @note Evaluates terminal conditions and caches result in gameStatus.
     */
    void processEndgame();

    /**
     * @brief Synchronizes castling rights, en passant square, and halfmove clock from FEN to currentState.
     * @note Updates currentState field values directly from internal Fen struct attributes.
     */
    void syncBitboardsFromBoard();
};

#endif // BOARD_H
