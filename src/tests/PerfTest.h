/**
 * @file PerfTest.h
 * @author Edward Koch
 * @brief Declares the PerfTest class for Perft move-generation benchmarking and verification.
 *
 * Revision History:
 * - E. Koch | 04/16/23 | Initial Creation of PerfTest class
 */
#ifndef PERF_TEST_H
#define PERF_TEST_H

#include <string>

// Forward Declaration
class Board;

class PerfTest
{
public:

    /**
     * @brief Runs the Perft benchmark on all standard test FEN positions up to a given depth.
     * @param maxDepth Maximum depth to test (clamped to 1..5, defaults to 5).
     */
    static void runAllPerft(int maxDepth = 5);

    /**
     * @brief Runs Perft divide on a single FEN position at the specified depth.
     * @param fen FEN string describing the starting position.
     * @param depth Search depth in plies.
     * @return Total number of leaf nodes reached at the given depth.
     */
    static int runPerft(const char* fen, int depth);

    /**
     * @brief Recursively counts leaf nodes at a given depth to validate move generation.
     * @param depth Remaining search depth in plies.
     * @param color Side to move at the current ply.
     * @return Total number of leaf nodes in the subtree.
     */
    static int perft(int depth, Colors color);

    /**
     * @brief Placeholder for timing move generation and execution efficiency.
     */
    static void timeT();

private:
    // Pointer to a Board for use in perft
    static Board* board;

    // Default Constructor
    PerfTest();

    // Default Destructor
    ~PerfTest();
};

#endif // PERF_TEST_H
