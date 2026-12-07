/**
 * @file TestBoardState.cpp
 * @brief Catch2 unit tests for board endgame detection (checkmate and stalemate).
 */
#include <catch2/catch_test_macros.hpp>
#include "core/Board.h"

/**
 * @brief Test case for board state and endgame scenarios.
 * @details This test case checks the detection of checkmate and stalemate conditions.
 */
TEST_CASE("Board State and Endgames", "[boardstate]") {
    /**
     * @brief Checkmate detection test section.
     * @details This section tests the detection of checkmate in the Scholar's mate final position.
     */
    SECTION("Checkmate detection (Scholar's mate final position)") {
        // Initialize the board with the position after 4. Qxf7#
        Board board("r1bqkb1r/pppp1Qpp/2n2n2/4p3/2B1P3/8/PPPP1PPP/RNB1K1NR b KQkq - 0 4");
        // Verify that the game status is WHITE_WIN
        REQUIRE(board.getGameStatus() == WHITE_WIN);
    }

    /**
     * @brief Stalemate detection test section.
     * @details This section tests the detection of stalemate with a classic position.
     */
    SECTION("Stalemate detection") {
        // Initialize the board with a classic stalemate position
        Board board("k7/2Q5/2K5/8/8/8/8/8 b - - 0 1");
        // Verify that the game status is DRAW_STALEMATE
        REQUIRE(board.getGameStatus() == DRAW_STALEMATE);
    }
}
