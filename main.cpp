//----------------------------------------------
//
// File: main.cpp
// Author: Edward Koch
// Description: Main file to start a chess game or run perft tests
//
// Revision History:
// Author       Date        Description
//----------------------------------------------
// E. Koch      03/03/23    Initial Development
// 
//----------------------------------------------
#include <iostream>
#include <string>

#include "Board.h"
#include "Game.h"
#include "Logger.h"
#include "PerfTest.h"

int main(int argc, char* argv[])
{
    // Check for command-line arguments
    if (argc > 1)
    {
        std::string arg = argv[1];
        if (arg == "--test" || arg == "-t")
        {
            if (argc > 2)
            {
                int maxDepth = std::stoi(argv[2]);
                std::cout << "Running performance tests (Perft) up to depth " << maxDepth << "...\n";
                PerfTest::runAllPerft(maxDepth);
            }
            else
            {
                std::cout << "Running full performance test suite (Perft)...\n";
                PerfTest::runAllPerft();
            }
            return 0;
        }
        else if (arg == "--fen" && argc > 2)
        {
            std::string fen = argv[2];
            int depth = (argc > 3) ? std::stoi(argv[3]) : 2;
            std::cout << "Running Perft on FEN: " << fen << " at depth " << depth << "\n";
            PerfTest::runPerft(fen.c_str(), depth);
            return 0;
        }
        else if (arg == "--help" || arg == "-h")
        {
            std::cout << "ChessEngine Usage:\n";
            std::cout << "  (no arguments)        Launch graphical user interface (GUI)\n";
            std::cout << "  --test, -t [depth]    Run full perft test suite (or up to specified depth)\n";
            std::cout << "  --fen <FEN> [depth]   Run Perft on a specific FEN string to given depth\n";
            return 0;
        }
    }

    // Default: Play Chess via GUI (or GUI main menu with test option)
    Game game;
    game.play();
    return 0;
}