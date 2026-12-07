/**
 * @file TestBitboards.cpp
 * @brief Catch2 unit tests for bitboard queries and initial board state checks.
 */
#include <catch2/catch_test_macros.hpp>
#include "core/Board.h"

/**
 * @brief Test suite for bitboard and board state queries.
 * @details This test suite checks various functionalities related to bitboard operations
 *          and board state queries, including piece and king positions, attack detection,
 *          and check status.
 */
TEST_CASE("Bitboard and Board State Queries", "[bitboards]") {
    /**
     * @brief Test section for starting FEN piece and king queries.
     * @details This section verifies the initial positions of the kings and a specific piece
     *          on a board initialized with the starting FEN.
     */
    SECTION("Starting FEN piece and king queries") {
        Board board(Chess::startingFen);

        // Verify the initial position of the white king
        REQUIRE(board.getKingSquare(WHITE) == E1);
        // Verify the initial position of the black king
        REQUIRE(board.getKingSquare(BLACK) == E8);
        // Verify the piece type at D1 (should be a queen)
        REQUIRE(board.getPieceTypeAt(D1) == QUEEN);
        // Verify the color of the piece at D1 (should be white)
        REQUIRE(board.getPieceColorAt(D1) == WHITE);
        // Verify that E4 is an empty square
        REQUIRE(board.isSquareEmpty(E4) == true);
        // Verify that the white king is not in check
        REQUIRE(board.isInCheck(WHITE) == false);
    }

    /**
     * @brief Test section for attack queries on check position.
     * @details This section checks the attack detection and check status on a specific
     *          board position where the white king is in check.
     */
    SECTION("Attack queries on check position") {
        Board board("4k3/8/8/8/4r3/8/8/4K3 w - - 0 1");

        // Verify that the white king is in check
        REQUIRE(board.isInCheck(WHITE) == true);
        // Verify that E1 is attacked by the black side
        REQUIRE(board.isSquareAttacked(E1, BLACK) == true);
        // Verify that D1 is not attacked by the black side
        REQUIRE(board.isSquareAttacked(D1, BLACK) == false);
    }
}
