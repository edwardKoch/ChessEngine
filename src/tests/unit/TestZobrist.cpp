/**
 * @file TestZobrist.cpp
 * @author Edward Koch
 * @brief Catch2 unit tests for Zobrist hashing and incremental updates.
 */
#include <catch2/catch_test_macros.hpp>
#include "core/Board.h"
#include "core/Zobrist.h"
#include "core/Move.h"

TEST_CASE("Zobrist Hashing and Incremental Updates", "[zobrist]") {
    SECTION("Initial board Zobrist key matches computed key") {
        Board board("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        REQUIRE(board.getZobristKey() == board.computeZobristKey());
    }

    SECTION("Incremental Zobrist updates match computed key across moves and undo") {
        Board board("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
        REQUIRE(board.getZobristKey() == board.computeZobristKey());

        mvVector* moves = board.getAllMoves(board.getFen()->activeColor);
        REQUIRE(moves != nullptr);

        for (const Move& move : *moves) {
            uint64_t keyBefore = board.getZobristKey();
            
            board.makeMove(move);
            uint64_t keyAfterIncremental = board.getZobristKey();
            uint64_t keyAfterComputed = board.computeZobristKey();

            REQUIRE(keyAfterIncremental == keyAfterComputed);

            board.undoMove();
            uint64_t keyAfterUndo = board.getZobristKey();
            REQUIRE(keyAfterUndo == keyBefore);
        }
    }
}

