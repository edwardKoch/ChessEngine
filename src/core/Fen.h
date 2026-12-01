//-------------------------------------------------------
//
// File: Fen.h
// Author: Edward Koch
// Description: Holds the declaration of the Fen Class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    04/04/23    Initial Creation of Fen class
//-------------------------------------------------------
#ifndef FEN_H
#define FEN_H

#include "core/ChessTypes.h"

/**
 * @brief Class to handle FEN (Forsyth-Edwards Notation) parsing and construction.
 */
class Fen
{
public:
    /**
     * @brief Constructor that initializes the Fen object with a given FEN string.
     * @param fenString The FEN string to parse.
     */
    Fen(const char* fenString);

    /**
     * @brief Default constructor that initializes an empty Fen object.
     */
    Fen();

    /**
     * @brief Destructor for the Fen class.
     */
    ~Fen();

    /**
     * @brief Parses a FEN string and populates the member variables.
     * @param fenString The FEN string to parse.
     */
    void parseFen(const char* fenString);

    /**
     * @brief Constructs a FEN string based on the current state of the variables.
     * @param pieces The FEN representation of the pieces.
     * @return The constructed FEN string.
     */
    const char* constructFen(const char* pieces);

    // Variables
    static const int MAX_FEN_LENGTH = 90;

    char fen[MAX_FEN_LENGTH];

    char piecePlacement[71];
    Colors activeColor;
    bool kingCastleWhite;
    bool queenCastleWhite;
    bool kingCastleBlack;
    bool queenCastleBlack;
    Squares enPassantTarget;
    int halfmoveClock;
    int fullmoveNumber;

private:

    /**
     * @brief Parses a FEN enpassant square to a Squares type.
     * @param file The file character of the enpassant square.
     * @param rank The rank character of the enpassant square.
     */
    void parseEnPassant(char file, char rank);
};

#endif // FEN_H
