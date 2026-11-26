# Comprehensive Plan: Symmetric Multiprocessing (SMP) / Root Parallelism Implementation for ChessEngine

## Executive Summary
This document outlines the detailed architectural and implementation plan for adding **Symmetric Multiprocessing (SMP) using Root Parallelism** to `ChessAI` (`ChessEngine`).

**Update (2026-11-25)**: Completed the prerequisite step of implementing `Board::clone()` and updating `ChessAI` function signatures to support pointer-based evaluation. Current implementation uses basic `std::async` for parallelism, which we are now upgrading to a more efficient worker-pool/chunking architecture for better load balancing and resource management.

---

## 1. Objectives & Requirements
1. **Parallel Speedup**: Utilize multiple CPU cores (`std::hardware_concurrency()`) during AI search (`ChessAI::getBestMove()`) to evaluate root move subtrees concurrently.
2. **Thread Safety & Isolation**: Maintain per-thread `Board` isolation via `Board::clone()` to ensure race-free evaluation.
3. **Optimized Load Balancing**: Move from unbounded `std::async` to a chunk-based distribution of work across a controlled number of worker threads to prevent over-subscription and improve core utilization.
4. **Correctness**: Preserve alpha-beta pruning semantics and ensure identical search results.

---

## 2. Technical Architecture & Design

### Target State (SMP Root Parallelism with Chunking)
1. **Generation & Ordering**: Generate and order root moves in `ChessAI::getBestMove()`.
2. **Worker Pool/Chunking**:
   - Determine `numThreads = std::thread::hardware_concurrency()`.
   - Partition `allMoves` into `numThreads` roughly equal-sized chunks.
3. **Execution**:
   - Each thread processes its assigned chunk of moves.
   - For each move, perform `Board::clone()`, `miniMax()`, and resource cleanup.
4. **Aggregation**: Collect results from worker threads, select the global best move based on alpha-beta thresholds, and return.

---

## 3. Step-by-Step Implementation Plan

### Step 3.1: Chunk-based Distribution (Worker Threads)
* **Goal**: Replace the 1-task-per-move pattern with a 1-thread-per-chunk pattern.
* **Mechanism**:
  - In `ChessAI::getBestMove`, divide the sorted `allMoves` vector into `N` segments.
  - Launch `N` worker threads. Each thread iterates through its assigned segment, clones the board, and evaluates moves.
  - Store results in a thread-safe container or return vectors of `RootMoveTask` results per thread.

### Step 3.2: Refactoring `ChessAI::getBestMove()`
* **Implementation Details**:
  - Update `getBestMove` to:
    1. Calculate `numThreads`.
    2. Divide `allMoves` into chunks.
    3. Use `std::async` or a vector of `std::thread` to manage worker execution.
    4. Aggregate results from all workers, updating global best path/evaluation.

### Step 3.3: Future-Proofing (Search Heuristics)
* **Transposition Table**: Post-SMP completion, implement Zobrist hashing to allow threads to share/cache evaluations.
* **Move Ordering**: Ensure `moveOrdering` is used before chunking to maximize the efficiency of alpha-beta pruning within each thread.

---

## 4. Verification & Testing Strategy
1. **Correctness**: Run regression `perft 4` and compare move selections against sequential execution.
2. **Performance Benchmarking**:
   - Compare `NPS` (Nodes Per Second) between `1 thread`, `4 threads`, and `8 threads`.
   - Document performance gains in `README.md`.

---

## 5. Next Steps
1. Refactor `ChessAI::getBestMove` to implement chunk-based work distribution.
2. Verify performance and ensure zero correctness regressions via standard Perft depth 4.
3. Begin Transposition Table implementation.