/**
 * @file TestFen.cpp
 * @brief Catch2 unit tests for FEN parsing and serialization round-trips.
 */
#include <catch2/catch_test_macros.hpp>
#include "core/Board.h"
#include "core/Fen.h"

/**
 * @brief Test case for FEN parsing and serialization.
 * @details This test case checks the functionality of FEN parsing and serialization
 *          by comparing the generated FEN string with the expected values.
 */
TEST_CASE("FEN Parsing and Serialization", "[fen]") {
    /**
     * @brief Test section for starting FEN round-trip.
     * @details This section tests the round-trip of the starting FEN string.
     *          It creates a board from the starting FEN, generates the FEN string,
     *          and checks if the generated FEN string contains the expected values.
     */
    SECTION("Starting FEN round-trip") {
        const char* startFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
        Board board(startFen);
        std::string generatedFen = board.getFenString();
        // Compare piece placement and basic fields
        REQUIRE(generatedFen.find("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR") != std::string::npos);
        REQUIRE(generatedFen.find("w") != std::string::npos);
        REQUIRE(generatedFen.find("KQkq") != std::string::npos);
    }

    /**
     * @brief Test section for custom FEN parsing with en-passant and castling rights.
     * @details This section tests the parsing of a custom FEN string that includes
     *          en-passant and castling rights. It creates a board from the custom FEN,
     *          generates the FEN string, and checks if the generated FEN string
     *          contains the expected values.
     */
    SECTION("Custom FEN parsing with en-passant and castling rights") {
        const char* customFen = "r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq e3 0 2";
        Board board(customFen);
        std::string generatedFen = board.getFenString();
        REQUIRE(generatedFen.find("r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R") != std::string::npos);
        REQUIRE(generatedFen.find("b") != std::string::npos);
        REQUIRE(generatedFen.find("e3") != std::string::npos);
    }
}
