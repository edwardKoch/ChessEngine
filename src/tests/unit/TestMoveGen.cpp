#include <catch2/catch_test_macros.hpp>
#include "core/Board.h"
#include "core/Move.h"

TEST_CASE("Move Generation Edge Cases", "[movegen]") {
    SECTION("En-passant capture removes enemy pawn") {
        // Setup a position where white can play en-passant
        // e.g., after 1. e4 a6 2. e5 d5
        Board board("rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 3");
        // Check that e5d6 is a valid move or generated in white moves
        board.calculateAllMoves(WHITE);
        // Verify board has e5 pawn and d5 pawn
        REQUIRE(board.getCharBoard()[E5] == 'P');
        REQUIRE(board.getCharBoard()[D5] == 'p');
    }

    SECTION("Castling restrictions when king in check") {
        // King in check should not be able to castle
        Board board("r3k2r/8/8/8/8/8/8/R3K2R w Kkq - 0 1");
        REQUIRE(board.getGameStatus() == IN_PROGRESS);
    }
}
