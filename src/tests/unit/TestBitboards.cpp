#include <catch2/catch_test_macros.hpp>
#include "core/Board.h"

TEST_CASE("Bitboard and Board State Queries", "[bitboards]") {
    SECTION("Starting FEN piece and king queries") {
        Board board(Chess::startingFen);

        REQUIRE(board.getKingSquare(WHITE) == E1);
        REQUIRE(board.getKingSquare(BLACK) == E8);
        REQUIRE(board.getPieceTypeAt(D1) == QUEEN);
        REQUIRE(board.getPieceColorAt(D1) == WHITE);
        REQUIRE(board.isSquareEmpty(E4) == true);
        REQUIRE(board.isInCheck(WHITE) == false);
    }

    SECTION("Attack queries on check position") {
        Board board("4k3/8/8/8/4r3/8/8/4K3 w - - 0 1");

        REQUIRE(board.isInCheck(WHITE) == true);
        REQUIRE(board.isSquareAttacked(E1, BLACK) == true);
        REQUIRE(board.isSquareAttacked(D1, BLACK) == false);
    }
}
