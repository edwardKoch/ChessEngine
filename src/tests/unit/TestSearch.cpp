/**
 * @file TestSearch.cpp
 * @brief Catch2 unit tests verifying ChessAI search findings (mate-in-1 and capturing an undefended queen).
 */
#include <catch2/catch_test_macros.hpp>
#include "core/Board.h"
#include "core/ChessAI.h"
#include "core/Move.h"
#include "core/ChessTypes.h"

/**
 * @brief Test case for ChessAI search capabilities.
 */
TEST_CASE("ChessAI Search Capabilities", "[search]") {
    SECTION("Mate-in-1") {
        Board board("r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4");
        ChessAI ai(WHITE, 2);
        Move best = ai.getBestMove(&board, WHITE);
        REQUIRE(best.start == H5);
        REQUIRE(best.end == F7);
    }

    SECTION("Capture undefended queen") {
        Board board("4k3/8/8/3q4/8/8/3R4/4K3 w - - 0 1");
        ChessAI ai(WHITE, 2);
        Move best = ai.getBestMove(&board, WHITE);
        REQUIRE(best.start == D2);
        REQUIRE(best.end == D5);
    }
}
