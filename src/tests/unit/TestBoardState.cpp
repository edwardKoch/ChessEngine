#include <catch2/catch_test_macros.hpp>
#include "core/Board.h"

TEST_CASE("Board State and Endgames", "[boardstate]") {
    SECTION("Checkmate detection (Scholar's mate final position)") {
        // 1. e4 e5 2. Qh5 Nc6 3. Bc4 Nf6 4. Qxf7#
        Board board("r1bqkb1r/pppp1Qpp/2n2n2/4p3/2B1P3/8/PPPP1PPP/RNB1K1NR b KQkq - 0 4");
        REQUIRE(board.getGameStatus() == WHITE_WIN);
    }

    SECTION("Stalemate detection") {
        // Classic stalemate position: Black king on a8, white queen on c7, white king on c6
        Board board("k7/2Q5/2K5/8/8/8/8/8 b - - 0 1");
        REQUIRE(board.getGameStatus() == DRAW_STALEMATE);
    }
}

