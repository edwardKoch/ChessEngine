# Comprehensive Plan: Transposition Table & SMP Implementation for ChessEngine

## Executive Summary
This document outlines the architectural and implementation plan for adding a **Transposition Table (TT)** and **Symmetric Multiprocessing (SMP) Root Parallelism** to the `ChessEngine`.

**Status (2026-11-25)**: 
- **Completed**: Chunk-based SMP implementation and root parallelism foundations.
- **In Progress**: Transposition Table (TT) implementation, currently integrating Zobrist hashing for efficient board state identification.

---

## 1. Objectives & Requirements
1. **Transposition Table (TT)**: Store evaluated board positions to avoid redundant searches and improve search efficiency.
2. **Parallel Speedup**: Utilize root parallelism during AI search to evaluate subtrees concurrently.
3. **Correctness**: Maintain consistency with standard `perft` benchmarks.

---

## 2. Technical Architecture & Design

### Transposition Table (TT) Implementation
1. **Zobrist Hashing**:
    - `Board` state tracked by a 64-bit `zobristKey`.
    - `Board::computeZobristKey()` for initialization and incremental updates in `makeMove`/`undoMove`.
2. **TT Data Structure**:
    - `TranspositionTable` struct/class containing: `hash`, `depth`, `score`, `flag` (EXACT, LOWERBOUND, UPPERBOUND), and `bestMove`.
    - Fixed-size pre-allocated table for performance.
3. **Integration**:
    - `ChessAI::miniMax()` queries the TT at the start of each node (transposition hit) and stores the result after evaluation.

---

## 3. Implementation Status

### Step 3.1: Transposition Table Infrastructure (In Progress)
- **Status**: Zobrist hash generator logic created and integrated into `Zobrist.h`. `Board` structure updated to support Zobrist keys.
- **Remaining**:
    - Complete incremental Zobrist updates in `Board.cpp` (making `makeMove`/`undoMove` track the key).
    - Fully implement `TranspositionTable` class in `src/core/TranspositionTable.cpp`.

### Step 3.2: ChessAI Integration
- **Status**: Pending.
- **Remaining**:
    - Update `ChessAI::miniMax` to read/write from the TT.
    - Implement TT hit-rate tracking/reporting for optimization.

### Step 3.3: SMP / Root Parallelism
- **Status**: Completed (Chunk-based distribution verified).

---

## 4. Verification & Testing Strategy
1. **Correctness**: Run regression `perft 4` and compare move selections against base implementation.
2. **Performance Benchmarking**:
    - Compare `NPS` (Nodes Per Second) before and after TT integration.
    - Ensure zero regressions in `perft` node counts.

---

## 5. Next Steps
1. **Finalize Board Integration**: Complete incremental Zobrist key maintenance within `Board::makeMove` and `undoMove`.
2. **Implement TT Class**: Finalize `TranspositionTable.cpp` methods for read/write.
3. **Hook into MiniMax**: Integrate the table into the search loop.
4. **Final Regression**: Run "Gold Standard" `perft 4` and verify performance.
