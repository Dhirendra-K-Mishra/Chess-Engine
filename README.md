# Chess Engine / Velvet Chess — Handoff Guide

This repository now contains a browser chess interface plus a local C++ engine backend bridge:

1. A C++ bitboard chess-engine prototype in `src/`.
2. A standalone browser chess interface at the repository root, named **Velvet Chess**.
3. A small Node proxy in `server/` that forwards browser requests to the compiled C++ engine.

The browser UI now uses the local proxy for analysis and move syncing, while the core move rules and board rendering are still handled in `script.js`.

## Quick start

### Browser UI

Serve the repository from a local HTTP server and open `index.html` in a modern browser. A simple option is:

```powershell
python -m http.server 8000
```

Then browse to `http://localhost:8000`.

The UI uses the local C++ engine through a Node proxy running on `http://localhost:3000`. If the proxy is unavailable, it falls back to the built-in local evaluation heuristics so the board still works.

The player name fields in the browser UI are editable by clicking either name, and the entered names persist across page reloads.

### C++ engine and proxy

Build the engine from the repository root:

```powershell
npm run build-engine
```

Start the local proxy:

```powershell
npm start
```

The proxy exposes routes such as `/position`, `/moves`, `/make`, `/fen`, `/eval`, `/status`, and `/health`.

### C++ diagnostic

With a C++17 compiler available from the repository root:

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic src\main.cpp src\board.cpp -o engine-checked.exe
.\engine-checked.exe
```

The current `main.cpp` supports a small CLI loop that can accept `position`, `moves`, `make`, `fen`, `eval`, `status`, and `quit` commands.

## Repository map

| Path | Role |
| --- | --- |
| `index.html` | Browser page structure, controls, player cards, move list, and feedback card. |
| `styles.css` | Responsive Velvet Chess visual design, fixed square board geometry, check and feedback styles. |
| `script.js` | Browser board state, move rules, legal-move filtering, clock, rendering, and Stockfish integration. |
| `src/types.h` | Bitboard primitives, enums, move encoding, and fixed-capacity `MoveList`. |
| `src/operation.h` | Safe bit helpers, popcount/LSB helpers, and random-number helpers. |
| `src/board.h`, `src/board.cpp` | Bitboard board model, magic attack tables, and prototype move generation. |
| `src/main.cpp` | C++ magic-table/queen-move diagnostic. |

## Browser application

### State and move pipeline

`script.js` stores all game state in module-level variables:

- `board`: 8×8 array; White pieces are uppercase, Black pieces lowercase.
- `turn`, `selected`, `legal`, `history`, `captured`, `enPassant`, `clocks`, and `gameOver`.
- `gameVersion`: increments on reset/undo so late asynchronous analysis cannot modify a newer board state.

`clickSquare()` selects a current-side piece and shows `legalMoves()`. `makeMove()` saves an undo snapshot, applies the move, updates en-passant state, checks for checkmate/stalemate, renders, then queues analysis.

`pseudoMoves()` generates ordinary movement and en-passant. `legalMoves()` simulates every pseudo move using `applyMove()` and rejects it if `inCheck()` finds the moving side's king attacked. `squareAttacked()` directly tests pawn, knight, king, rook/queen, and bishop/queen attack patterns.

### Implemented rules

- Standard movement for pawns, knights, bishops, rooks, queens, and kings.
- Captures, pawn double pushes, automatic queen promotion, and en-passant.
- King-safety filtering: only moves that resolve a check or otherwise leave the king safe are selectable.
- Check highlight, checkmate, stalemate, resign, undo, board flip, and per-side 10-minute clocks.

### Known browser limitations

- **Castling is not implemented.** The UI has no castling-right state, and analysis FEN deliberately uses `-` for castling rights.
- Promotion always creates a queen; there is no promotion-choice dialog.
- The board is a local two-player UI; it has no persistence, multiplayer, PGN import/export, or C++ engine connection.
- Flipping changes the rendered board but does not currently reverse the displayed rank/file labels.
- Move notation is coordinate notation (for example, `e2e4`), not SAN.

Address these items before describing the browser rules as a complete tournament-chess implementation.

## Engine-backed move feedback

### Loading and protocol

The browser no longer depends on the remote Stockfish worker for basic feedback. Instead, it calls the local proxy, which forwards the current FEN to the C++ engine and returns a simple evaluation value. That score is converted to the mover's perspective and attached to each move as feedback.

If the proxy is unavailable, the app falls back to a local search-based evaluator so move feedback remains available.

For each move, the app analyzes both the pre-move and post-move FEN. The resulting scores are normalized to the mover's perspective and converted to centipawn loss. `history` entries receive:

```js
analysis: { state: 'pending' | 'done' | 'error', label?, loss?, detail? }
```

Pending analysis is shown as `…`; completed analysis renders a color-coded label beside the coordinate move. If loading or search fails, the UI shows `Unavailable` but play is unaffected.

### Classification thresholds

| Label | Rule |
| --- | --- |
| Brilliant | ≤10 cp loss and a non-pawn piece moves to an attacked, empty square. |
| Great | ≤15 cp loss. |
| Excellent | ≤35 cp loss. |
| Good | ≤70 cp loss. |
| Normal | ≤120 cp loss. |
| Bad | ≤220 cp loss. |
| Very Bad | ≤450 cp loss. |
| Blunder | >450 cp loss. |

These are lightweight, quick-search heuristics. A “Brilliant” label is not a deep-engine proof; increase depth or add MultiPV/best-line handling if more rigorous classification is required.

### Engine troubleshooting

1. Build the engine binary first with `npm run build-engine`.
2. Start the local proxy with `npm start` before opening the browser UI.
3. Confirm the proxy is reachable at `http://localhost:3000/health`.
4. If the proxy is unavailable, the UI gracefully falls back to the local analysis heuristics.
5. Open browser DevTools if requests fail; the integration point is the `ENGINE_PROXY_URL` constant near the top of `script.js`.

## C++ engine prototype

### Design

The C++ board uses 12 piece bitboards and three occupancy bitboards. Sliding attacks use magic-number lookup tables:

- Rook table: `rook_attacks[64][4096]`
- Bishop table: `bishop_attacks[64][512]`
- `init_magic_tables()` is protected by `std::call_once`.

The initialization and lookup boundaries were hardened:

- Bit functions validate squares before shifting.
- Magic helpers validate square and table index before access.
- `MoveList` is zero-initialized and bounds-checked.
- `generate_moves()` returns safely for a null list.

### Current C++ limitations

- `Board::generate_moves()` is a working prototype for legal move generation and supports the core piece moves plus castling and en-passant filtering.
- `find_magic_number()` is declared in `board.h` but has no definition; do not call it until it is implemented.
- The browser UI and C++ engine now share move and evaluation data through the local proxy, but the engine is still a prototype rather than a full tournament-strength chess engine.

## Recommended next steps

1. Implement castling rights and selectable promotion in the browser, then include both in FEN serialization.
2. Add focused browser tests for check evasion, en-passant, promotion, undo, and analysis-result invalidation.
3. Add a lightweight local server/build script so the browser app is launched consistently.
4. Choose one engine path: complete the C++ engine and expose it through a backend/WASM bridge, or keep Stockfish as the browser analyzer and treat the C++ project as a separate learning prototype.
5. Add PGN/SAN support and persistent game storage only after the rules model is complete.

## Verification performed

- C++ source was compiled with C++17 warnings enabled; the diagnostic produced the expected d4 queen move output.
- `script.js` was syntax-checked with Node by piping it to `node --check -`.
- `git diff --check` passed after the UI and analysis changes.

