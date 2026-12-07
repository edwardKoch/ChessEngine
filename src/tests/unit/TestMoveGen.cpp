/**
 * @file TestMoveGen.cpp
 * @brief Catch2 unit tests for move generation edge cases (en passant, castling, pins).
 */
#include <catch2/catch_test_macros.hpp>
#include "core/Board.h"
#include "core/Move.h"

/**
 * @brief Test suite for edge cases in move generation.
 * @details This test suite checks various edge cases related to move generation,
 * including en-passant captures, castling, and pinned pieces.
 */
TEST_CASE("Move Generation Edge Cases", "[movegen]") {
    /**
     * @brief Test case for en-passant capture.
     * @details This test case sets up a position where white can capture a black pawn
     * en-passant and verifies that the capture is correctly generated and executed.
     */
    SECTION("En-passant capture removes enemy pawn") {
        // Setup a position where white can play en-passant (e5xd6)
        Board board("rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 3");
        mvVector* moves = board.getAllMoves(WHITE);
        REQUIRE(moves != nullptr);

        Move epMove;
        bool foundEp = false;
        for (const Move& m : *moves) {
            if (m.start == E5 && m.end == D6) {
                epMove = m;
                foundEp = true;
                break;
            }
        }

        REQUIRE(foundEp);
        board.makeMove(epMove);
        REQUIRE(board.getCharBoard()[D5] == '-');
        REQUIRE(board.getCharBoard()[D6] == 'P');
    }

    /**
     * @brief Test case for castling when king is in check.
     * @details This test case sets up a position where white's king is in check
     * and verifies that castling moves are not generated.
     */
    SECTION("Castling blocked when king is in check") {
        // White king on E1 in check from Black rook on E2
        Board board("4k3/8/8/8/8/8/4r3/R3K2R w KQ - 0 1");
        mvVector* moves = board.getAllMoves(WHITE);
        REQUIRE(moves != nullptr);

        for (const Move& m : *moves) {
            REQUIRE_FALSE((m.start == E1 && (m.end == G1 || m.end == C1)));
        }
    }

    /**
     * @brief Test case for pinned piece movement.
     * @details This test case sets up a position where a white rook is pinned to
     * the white king and verifies that the rook cannot move off the pin line.
     */
    SECTION("Pinned piece cannot move off pin line") {
        // White rook on E2 pinned to White king on E1 by Black rook on E4
        Board board("4k3/8/8/8/4r3/8/4R3/4K3 w - - 0 1");
        mvVector* moves = board.getAllMoves(WHITE);
        REQUIRE(moves != nullptr);

        for (const Move& m : *moves) {
            REQUIRE_FALSE((m.start == E2 && (m.end == D2 || m.end == F2)));
        }
    }
}
