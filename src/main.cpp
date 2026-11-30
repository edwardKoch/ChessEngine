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

#include "core/Board.h"
#include "core/Game.h"
#include "core/Logger.h"
#include "tests/PerfTest.h"

// @purpose: Prints command-line usage instructions and available flags to stdout.
// @parameters: progName - executable name (argv[0]) used in usage examples
// @return: None
void printUsage(const char* progName)
{
    std::cout << "ChessEngine Usage:\n"
              << "  " << progName << "               Launch the graphical user interface (GUI)\n"
              << "  " << progName << " --perft [depth] Run all performance tests (Perft) up to optional depth (1-5) and exit\n"
              << "  " << progName << " --fen <FEN> <depth> Run perft on a custom FEN string\n"
              << "  " << progName << " --help       Display this help message\n";
}

// @purpose: Program entry point. Parses optional CLI flags (--perft, --fen, --help)
//           for headless benchmarking, or launches the interactive SFML GUI game loop
//           when invoked with no arguments.
// @parameters: argc - argument count
//              argv - argument vector
// @return: int - 0 on success, 1 on invalid CLI arguments
int main(int argc, char* argv[])
{
    if (argc > 1)
    {
        std::string arg1 = argv[1];
        if (arg1 == "--perft" || arg1 == "-p")
        {
            int depth = 5;
            if (argc >= 3)
            {
                depth = std::stoi(argv[2]);
            }
            std::cout << "Running all performance tests (Perft) to depth " << depth << "...\n";
            PerfTest::runAllPerft(depth);
            return 0;
        }
        else if (arg1 == "--fen" || arg1 == "-f")
        {
            if (argc >= 4)
            {
                const char* fen = argv[2];
                int depth = std::stoi(argv[3]);
                std::cout << "Running perft on FEN: \"" << fen << "\" to depth " << depth << "...\n";
                PerfTest::runPerft(fen, depth);
                return 0;
            }
            else
            {
                std::cerr << "Error: --fen requires a FEN string and a depth integer.\n";
                printUsage(argv[0]);
                return 1;
            }
        }
        else if (arg1 == "--help" || arg1 == "-h")
        {
            printUsage(argv[0]);
            return 0;
        }
        else
        {
            std::cerr << "Unknown option: " << arg1 << "\n";
            printUsage(argv[0]);
            return 1;
        }
    }

    // Play Chess (GUI)
    Game game;
    game.play();
    return 0;
}
