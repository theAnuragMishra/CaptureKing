# CaptureKing Chess

A custom chess variant where kings can be captured — no check or checkmate, just fight to the death. Built in C++17 with SFML 3.

## Rules

CaptureKing differs from standard chess in these ways:

1. **King can move into attacked squares** — no check concept
2. **King can be captured** — game ends immediately when a king is taken
3. **Castling only requires**: king/rook unmoved + clear path (no check validation)
4. **No stalemate** — the king can always move somewhere
5. **Standard draw conditions still apply**: 50-move rule, threefold repetition

All other rules are standard (en passant, pawn promotion, etc.)

## Features

- Fully playable GUI with drag-and-drop and click-to-move
- AI opponent using Minimax + alpha-beta pruning with piece-square tables
- Selectable difficulty: Easy (depth 2), Medium (depth 4), Hard (depth 6)
- Color picker at game start — choose White or Black
- AI thinking indicator in sidebar
- Move history panel with scrolling
- Pawn promotion dialog (Q / R / B / N)
- Board rank/file labels
- Game-over overlay with result and New Game / Quit buttons
- 50-move rule and threefold repetition draw detection

## Building

### Requirements

- C++17 compiler (g++ or clang++)
- SFML 3.x (`brew install sfml` on macOS)

### Build

```bash
make
```

### Run

```bash
./CaptureKing
```

### Tests

```bash
make test
```

## Project Structure

```
CaptureKing/
├── src/
│   ├── core/
│   │   ├── Position.h/cpp     - Board position
│   │   ├── Move.h/cpp         - Move representation
│   │   ├── Piece.h/cpp        - Abstract base piece (with clone())
│   │   ├── Board.h/cpp        - 8x8 board, deep-copyable for AI search
│   │   └── GameState.h/cpp    - Game lifecycle and status
│   ├── pieces/
│   │   ├── Pawn.h/cpp
│   │   ├── Rook.h/cpp
│   │   ├── Knight.h/cpp
│   │   ├── Bishop.h/cpp
│   │   ├── Queen.h/cpp
│   │   └── King.h/cpp         - No check restrictions
│   ├── ai/
│   │   ├── AIPlayer.h
│   │   └── AIPlayer.cpp       - Minimax + alpha-beta, MVV-LVA move ordering
│   └── ui/
│       ├── GameWindow.h/cpp   - Main window, event loop, AI integration
│       ├── BoardRenderer.h/cpp
│       ├── PieceRenderer.h/cpp - Unicode piece symbols via DejaVuSans
│       ├── MoveHistory.h/cpp
│       └── Menu.h/cpp
├── tests/
│   ├── test_custom_rules.cpp  - Validates all 4 custom rule behaviours
│   └── test_simple.cpp
├── assets/
│   └── fonts/
│       └── DejaVuSans.ttf     - Bundled font (no system fonts used)
├── Makefile
└── README.md
```

## Implementation Status

### Complete

- [x] Core chess engine (all 6 piece types, all special moves)
- [x] Custom CaptureKing rules (no check, king capture wins)
- [x] GUI: board, pieces, drag-and-drop, click-to-move
- [x] Special move detection in GUI (castling, en passant, promotion dialog)
- [x] Move history sidebar panel with mouse-wheel scrolling
- [x] Captured pieces display in sidebar (sorted by value)
- [x] Last-move highlight (golden overlay on from/to squares)
- [x] Game-over overlay
- [x] AI opponent (Minimax + alpha-beta, piece-square tables, MVV-LVA)
- [x] AI runs on background thread; result applied on main thread
- [x] Board deep-copy for AI search tree (via `Piece::clone()`)
- [x] Color picker overlay at game start
- [x] Difficulty selector (Easy / Medium / Hard) in overlay and sidebar
- [x] "AI thinking..." indicator
- [x] Rank/file labels on board
- [x] All unit tests passing
- [x] Sound effects (move, capture, game over)
- [x] Animations

### Planned / In Progress

## License

Educational / personal project.
