/**
 * @file TestTT.cpp
 * @author Edward Koch
 * @brief Catch2 unit tests for TranspositionTable, TTEntry size, move packing, and mate score normalization.
 */
#include <catch2/catch_test_macros.hpp>
#include "core/TranspositionTable.h"
#include "core/Move.h"
#include "core/ChessTypes.h"

TEST_CASE("Transposition Table and TTEntry Unit Tests", "[tt]") {
    SECTION("TTEntry size is exactly 16 bytes") {
        REQUIRE(sizeof(TTEntry) == 16);
    }

    SECTION("Move packing and unpacking round-trip") {
        // Normal move E2 -> E4
        Move m1(E2, E4);
        uint16_t packed1 = packMove(m1);
        Squares start1, end1;
        char promo1;
        unpackMove(packed1, start1, end1, promo1, WHITE);
        REQUIRE(start1 == E2);
        REQUIRE(end1 == E4);
        REQUIRE(promo1 == '\0');

        // Promotion move E7 -> E8 with Queen promotion (White)
        Move m2(E7, E8, 'Q');
        uint16_t packed2 = packMove(m2);
        Squares start2, end2;
        char promo2;
        unpackMove(packed2, start2, end2, promo2, WHITE);
        REQUIRE(start2 == E7);
        REQUIRE(end2 == E8);
        REQUIRE(promo2 == 'Q');

        // Promotion move E2 -> E1 with knight promotion (Black)
        Move m3(E2, E1, 'n');
        uint16_t packed3 = packMove(m3);
        Squares start3, end3;
        char promo3;
        unpackMove(packed3, start3, end3, promo3, BLACK);
        REQUIRE(start3 == E2);
        REQUIRE(end3 == E1);
        REQUIRE(promo3 == 'n');
    }

    SECTION("TranspositionTable store and probe exact matches") {
        TranspositionTable tt(1024); // Will round up to power of 2 (1024)
        uint64_t key = 0x123456789ABCDEF0ULL;
        int depth = 5;
        int score = 150;
        int eval = 120;
        uint16_t packedMove = packMove(Move(E2, E4));
        int ply = 2;

        tt.store(key, depth, score, eval, TT_EXACT, packedMove, ply);

        int outScore = 0;
        uint16_t outMove = 0;
        bool hit = tt.probe(key, depth, -1000, 1000, outScore, outMove, ply);

        REQUIRE(hit == true);
        REQUIRE(outScore == score);
        REQUIRE(outMove == packedMove);
    }

    SECTION("Mate score normalization and ply adjustment") {
        TranspositionTable tt(256);
        uint64_t key = 0x8877665544332211ULL;
        int depth = 4;
        int mateScore = MATE_SCORE - 2; // Mate in 2 from root
        int eval = 500;
        uint16_t packedMove = packMove(Move(D1, D8));
        int plyAtStore = 3;

        // Store at ply 3
        tt.store(key, depth, mateScore, eval, TT_EXACT, packedMove, plyAtStore);

        // Probe at ply 5 (2 plies deeper search/tree distance)
        int outScore = 0;
        uint16_t outMove = 0;
        int plyAtProbe = 5;
        bool hit = tt.probe(key, depth, -32000, 32000, outScore, outMove, plyAtProbe);

        REQUIRE(hit == true);
        // Stored normalized: mateScore + plyAtStore (30000 - 2 + 3 = 30001)
        // Probed denormalized: stored - plyAtProbe (30001 - 5 = 29996, which is MATE_SCORE - 4, mate in 4)
        REQUIRE(outScore == (mateScore - (plyAtProbe - plyAtStore)));
    }

    SECTION("Bound flags filtering (Lowerbound and Upperbound)") {
        TranspositionTable tt(256);
        uint64_t key = 0xAAAA555511112222ULL;
        int depth = 3;
        int score = 100;
        uint16_t packedMove = packMove(Move(G1, F3));

        // Store as LOWERBOUND (score >= beta)
        tt.store(key, depth, score, 80, TT_LOWERBOUND, packedMove, 0);

        int outScore = 0;
        uint16_t outMove = 0;

        // Probe with beta = 90 (score 100 >= beta 90 -> valid)
        bool hitValid = tt.probe(key, depth, -1000, 90, outScore, outMove, 0);
        REQUIRE(hitValid == true);
        REQUIRE(outScore == score);

        // Probe with beta = 110 (score 100 < beta 110 -> invalid for lowerbound)
        bool hitInvalid = tt.probe(key, depth, -1000, 110, outScore, outMove, 0);
        REQUIRE(hitInvalid == false);
        // But move should still be returned on key match!
        REQUIRE(outMove == packedMove);
    }
}