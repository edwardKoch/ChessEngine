#include <catch2/catch_test_macros.hpp>
#include "core/Board.h"
#include "core/Fen.h"

TEST_CASE("FEN Parsing and Serialization", "[fen]") {
    SECTION("Starting FEN round-trip") {
        const char* startFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
        Board board(startFen);
        std::string generatedFen = board.getFenString();
        // Compare piece placement and basic fields
        REQUIRE(generatedFen.find("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR") != std::string::npos);
        REQUIRE(generatedFen.find("w") != std::string::npos);
        REQUIRE(generatedFen.find("KQkq") != std::string::npos);
    }

    SECTION("Custom FEN parsing with en-passant and castling rights") {
        const char* customFen = "r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq e3 0 2";
        Board board(customFen);
        std::string generatedFen = board.getFenString();
        REQUIRE(generatedFen.find("r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R") != std::string::npos);
        REQUIRE(generatedFen.find("b") != std::string::npos);
        REQUIRE(generatedFen.find("e3") != std::string::npos);
    }
}
