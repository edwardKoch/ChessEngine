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

/**
 * @brief Prints command-line usage instructions and available flags to stdout.
 * @param progName Executable name (argv[0]) used in usage examples.
 * @return void
 * @note Outputs standard usage information to standard output stream.
 */
void printUsage(const char* progName)
{
    // Print the usage banner and command options using the provided executable name
    std::cout << "ChessEngine Usage:\n"
              << "  " << progName << "               Launch the graphical user interface (GUI)\n"
              << "  " << progName << " --perft [depth] Run all performance tests (Perft) up to optional depth (1-5) and exit\n"
              << "  " << progName << " --fen <FEN> <depth> Run perft on a custom FEN string\n"
              << "  " << progName << " --help       Display this help message\n";
}

/**
 * @brief Program entry point. Parses optional CLI flags (--perft, --fen, --help) for headless benchmarking, or launches the interactive SFML GUI game loop when invoked with no arguments.
 * @param argc Argument count from operating system invocation.
 * @param argv Argument vector containing command-line parameter strings.
 * @return int Returns 0 on successful execution or valid exit, and 1 on invalid command-line arguments or unknown options.
 * @note Inspects argv[1] to determine execution mode (benchmark perft, custom FEN perft, help, or GUI game loop).
 */
int main(int argc, char* argv[])
{
    // Check if command-line arguments were provided beyond executable name
    if (argc > 1)
    {
        // Extract the first argument string to identify command flag
        std::string arg1 = argv[1];
        // Check if user requested perft performance benchmarking
        if (arg1 == "--perft" || arg1 == "-p")
        {
            int depth = 5;
            // Parse custom depth if provided in arguments
            if (argc >= 3)
            {
                depth = std::stoi(argv[2]);
            }
            std::cout << "Running all performance tests (Perft) to depth " << depth << "...\n";
            // Execute standard perft test suite up to requested depth
            PerfTest::runAllPerft(depth);
            return 0;
        }
        // Check if user requested perft on a specific custom FEN string
        else if (arg1 == "--fen" || arg1 == "-f")
        {
            // Verify sufficient arguments are provided for FEN and depth
            if (argc >= 4)
            {
                const char* fen = argv[2];
                int depth = std::stoi(argv[3]);
                std::cout << "Running perft on FEN: \"" << fen << "\" to depth " << depth << "...\n";
                // Execute perft on the specified FEN string and depth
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
        // Check if user requested help documentation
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

    // Initialize and run the interactive graphical chess game loop
    Game game;
    game.play();
    return 0;
}
