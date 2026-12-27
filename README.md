# Tic Tac Toe Arena — Web Edition

A browser-playable Tic Tac Toe project with a **C game engine** compiled to WebAssembly and an HTML/CSS/JavaScript frontend.

## Data structures and algorithms
- **Linked list:** stores the move history. Undo removes the latest move (and, in computer mode, the matching player/computer turn).
- **Binary game tree:** game states are represented with a left-child/right-sibling binary-tree layout. The computer evaluates possible states using the Minimax algorithm.
- **Minimax:** chooses a move that maximizes the computer's result while assuming the opponent also chooses the best move.

## Features
- Two-player mode
- Play against computer
- Scoreboard for X, O and draws
- Undo and new-round controls
- Move history

## Build the WebAssembly game engine

Install Emscripten and open its command prompt/terminal in this project folder. Run:

```bash
emcc tictactoe_web.c -O2 -s WASM=1 -s MODULARIZE=1 -s EXPORT_ES6=1 -s ENVIRONMENT=web -s ALLOW_MEMORY_GROWTH=1 -s "EXPORTED_FUNCTIONS=['_game_init','_game_move','_game_undo','_game_cell','_game_turn','_game_result','_game_xwins','_game_owins','_game_draws','_game_is_cpu','_game_move_count','_game_move_position','_game_move_player']" -o game.js
```

This creates `game.js` and `game.wasm`. Keep both in the same folder as `index.html`, `style.css` and `app.js`.

## Publish with GitHub Pages
1. Create a GitHub repository, for example `TicTacToeArena`.
2. Upload `index.html`, `style.css`, `app.js`, `tictactoe_web.c`, `game.js`, and `game.wasm`.
3. Open **Settings → Pages**.
4. Under Build and deployment, choose **Deploy from a branch**.
5. Select `main` and `/ (root)`, then Save.
6. GitHub will provide a website URL ending in `.github.io/TicTacToeArena/`.

Do not upload only the C source and HTML files: the compiled `game.js` and `game.wasm` files are needed for the browser game to run.
