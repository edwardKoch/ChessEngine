# Comprehensive Plan: Symmetric Multiprocessing (SMP) / Root Parallelism Implementation for ChessEngine

## Executive Summary
This document outlines the detailed architectural and implementation plan for adding **Symmetric Multiprocessing (SMP) using Root Parallelism** to `ChessAI` (`ChessEngine`), as detailed in our Future Improvements roadmap (`README.md`).

**Update (2026-11-25)**: Completed the prerequisite step of implementing `Board::clone()` and updating `ChessAI` function signatures to support pointer-based evaluation, successfully maintaining performance baseline (71k NPS) across regression testing.

---

## 1. Objectives & Requirements
1. **Parallel Speedup**: Utilize multiple CPU cores (`std::hardware_concurrency()`) during AI search (`ChessAI::getBestMove()`) to evaluate root move subtrees concurrently, significantly reducing search latency at higher depths.
2. **Thread Safety & State Isolation**: Eliminate race conditions on board state by ensuring each worker thread operates on a fully isolated, thread-local copy or FEN-synchronized `Board` instance.
3. **Correctness & Determinism**: Preserve exact alpha-beta pruning semantics and ensure perft/search move correctness without regression.
4. **Standard C++ Concurrency**: Implement using standard C++17 threading facilities (`std::thread`, `std::async`, `std::future`, `std::mutex`), avoiding external library dependencies (keeping SFML and standard library as the sole dependencies).

---

## 2. Technical Architecture & Design

### Current State vs. Target State
* **Current (`ChessAI::getBestMove`)**:
  - Generates root moves for White or Black.
  - Iterates sequentially through each root move, making the move on the shared `board` pointer, calling `miniMax()` recursively, and undoing the move.
  - Limits CPU core utilization to 1 thread.
* **Target (SMP Root Parallelism)**:
  - Generate and order root moves.
  - Distribute root moves among a pool of worker threads.
  - Each thread instantiates or clones a thread-local `Board` object initialized from the current root FEN (or deep-copied board state).
  - Each thread executes `miniMax()` on its assigned root move subtree independently.
  - Aggregate evaluations and principal variations, select the best root move, and return it.

---

## 3. Step-by-Step Implementation Plan

### Step 3.1: Board Cloning / FEN Serialization Helper
* **Requirement**: Worker threads need isolated board states.
* **Approach**:
  - Ensure `Board` supports robust FEN export/import (`Fen::exportFEN` / `Fen::importFEN` or a copy constructor / `clone()` method).
  - *Alternative/Preferred*: Since FEN string generation and parsing is already implemented and robust (`Fen::generateFEN(board)` and `Fen::loadBoardFromFEN(...)`), worker threads can be initialized instantly by taking a snapshot FEN of the root board state (`std::string rootFen = Fen::generateFEN(board);`) and loading it into a thread-local `Board localBoard; Fen::loadBoardFromFEN(&localBoard, rootFen);`.

### Step 3.2: Worker Task Structure & Signature
* **Data Structures**:
  - Define a worker task / result struct:
    ```cpp
    struct RootMoveTask {
        Move move;
        int eval;
        mvVector variation;
    };
    ```
* **Worker Function**:
  - Create a helper method on `ChessAI`:
    ```cpp
    RootMoveTask evaluateRootMove(std::string rootFen, Move move, int depth, int alpha, int beta, Colors nextColor);
    ```
  - Inside `evaluateRootMove`:
    1. Construct a local `Board` instance.
    2. Load `rootFen` into the local board.
    3. Make the root `move`.
    4. Call `miniMax(moveHistoryBack, depth - 1, alpha, beta, nextColor)`.
    5. Return the resulting evaluation and variation.

### Step 3.3: Refactoring `ChessAI::getBestMove()` for Parallel Execution
* **Concurrency Management with `std::async` or `std::vector<std::future<...>>`**:
  - In `ChessAI::getBestMove(Board* boardIn, Colors color)`:
    1. Generate `allMoves` and call `moveOrdering(&allMoves)`.
    2. Export root board FEN: `std::string rootFen = Fen::generateFEN(boardIn);`.
    3. Determine active thread count: `size_t numThreads = std::min(allMoves.size(), static_size_t>(std::max(1u, std::hardware_concurrency())));`.
    4. Dispatch asynchronous tasks using `std::async(std::launch::async, ...)` or a thread pool / `std::vector<std::future<RootMoveTask>>`:
       ```cpp
       std::vector<std::future<RootMoveTask>> futures;
       for (const auto& move : allMoves) {
           futures.push_back(std::async(std::launch::async, &ChessAI::evaluateRootMove, this, rootFen, move, DEPTH - 1, alpha, beta, (color == WHITE ? BLACK : WHITE)));
       }
       ```
    5. Collect and aggregate results from `futures`, updating best evaluation, alpha/beta bounds, and principal variations.

### Step 3.4: Synchronization & Alpha-Beta Window Coordination (Aspiration / Shared Alpha-Beta)
* **Challenge in Root Parallelism**: Unlike sequential alpha-beta where `alpha` and `beta` are updated immediately after each move, parallel root search evaluates moves concurrently with initial `alpha = INT_MIN` and `beta = INT_MAX` (or shared atomic bounds).
* **Approach**:
  - **Phase 1 (Independent Root Parallelism)**: Evaluate all root moves independently in parallel with fixed initial window (`INT_MIN`, `INT_MAX`), then pick the maximum/minimum result. This is extremely clean, thread-safe, and avoids mutex contention on `alpha`/`beta`.
  - **Phase 2 (Optional refinement)**: If necessary, order moves such that the expected best move (e.g. from transposition table or last PV) is evaluated first, or share bounds using `std::atomic<int>`. For initial SMP implementation, Phase 1 (independent subtree evaluation with reduction at root) guarantees zero race conditions and robust scaling.

---

## 4. Verification & Testing Strategy

1. **Correctness Verification**:
   - Run AI vs. AI or Perft suites before and after SMP implementation to ensure identical best-move selections for benchmark positions.
2. **Performance Benchmarking**:
   - Benchmark search times and Nodes Per Second (NPS) across different thread counts (`1`, `2`, `4`, `8` threads) on standard positions.
3. **Regression Testing**:
   - Execute the complete regression test suite (`perft` suite) to ensure zero regressions in move generation and board state integrity.

---

## 5. Next Steps
1. Refactor `evaluateRootMove` to take advantage of `Board::clone()` instead of FEN strings (as FEN string conversion is slightly more expensive).
2. Update `ChessAI::getBestMove` logic to leverage the now-available parallel task structure.
3. Monitor performance and benchmark gains.
