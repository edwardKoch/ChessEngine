# ChessEngine

**ChessEngine** is a custom C++ chess engine built from scratch. 

## Project Background

This project was originally developed purely by **human effort** (by Edward Koch), featuring a robust board representation, move generator, FEN parser, minimax/alpha-beta search AI (`ChessAI`), and performance testing suite (`Perft`). 

Currently, this repository serves as a playground and learning environment for exploring and mastering **agentic coding workflows** with AI coding agents (such as Cline).

---

## Project Structure & Architecture

- **`main.cpp`**: Entry point for running games or performance benchmarking.
- **`Board.cpp / Board.h`**: Core board state representation, move generation, execution, and validation.
- **`Move.cpp / Move.h`**: Move encoding and decoding logic.
- **`ChessAI.cpp / ChessAI.h`**: Minimax / Alpha-Beta search AI, move ordering, and evaluation functions.
- **`Fen.cpp / Fen.h`**: FEN string import and export.
- **`PerfTest.cpp / PerfTest.h`**: Performance (`perft`) testing suite validating move generator correctness and node counts against standard chess positions.
- **`Game.cpp / Game.h`**: Game loop management and user interaction.
- **`ChessGraphics.cpp / ChessGraphics.h`**: Graphical interface rendering / display utilities.

---

## Build & Run Instructions

Since this is a Visual Studio C++ project on Windows (`win32` / `x64`), follow this safe build-and-run sequence:

1. **Terminate any lingering instances**:
   ```powershell
   Get-Process -Name "*ChessEngine*" -ErrorAction SilentlyContinue | Stop-Process -Force
   ```

2. **Build Solution (Assert 0 Error(s))**:
   ```powershell
   & "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" ChessEngine.sln /p:Configuration=Release /p:Platform=x64
   ```

3. **Run Executable**:
   ```powershell
   .\x64\Release\ChessEngine.exe
   ```

---

## Future Improvements

As part of our agentic workflow roadmap, we plan to implement the following enhancements:

1. **Search & AI Optimizations**:
   * **Transposition Table (Hash Table)**: Implement Zobrist hashing and a transposition table to cache evaluated positions and avoid redundant subtree searches.
   * **Iterative Deepening**: Upgrade fixed-depth searches to iterative deepening to support PV-based move ordering and time management.
   * **Quiescence Search**: Extend leaf-node evaluations with quiescence search to resolve tactical capture sequences and eliminate the horizon effect.

2. **Advanced Evaluation**:
   * **Tapered Evaluation**: Phased evaluation weights transitioning smoothly between opening/middlegame and endgame phase tables.
   * **Pawn Structure & King Safety**: Advanced scoring for passed, isolated, and doubled pawns, alongside king shield protection.

3. **Testing, Benchmarking & Tooling**:
   * **High-Resolution Benchmarking**: Microsecond/millisecond timing with precise Nodes Per Second (NPS) reporting.
   * **UCI Protocol Support**: Universal Chess Interface protocol implementation to integrate with standard chess GUIs.
