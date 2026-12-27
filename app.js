
const $ = (id) => document.getElementById(id);

const home = $("home");
const game = $("game");
const cells = [...document.querySelectorAll(".cell")];

let wasm = null;
let currentMode = "PVP";

const char = (code) => String.fromCharCode(code);

// Show errors directly on the home screen
const notice = document.createElement("p");
notice.id = "loadNotice";
notice.className = "load-notice";
home.appendChild(notice);

function showError(message) {
  notice.textContent = message;
  notice.classList.add("visible");
}

function clearError() {
  notice.textContent = "";
  notice.classList.remove("visible");
}

// Attach button events immediately
$("pvpBtn").addEventListener("click", () => startGame("PVP"));
$("cpuBtn").addEventListener("click", () => startGame("CPU"));
$("menuBtn").addEventListener("click", showHome);
$("newBtn").addEventListener("click", newRound);
$("undoBtn").addEventListener("click", undo);

cells.forEach((cell) => {
  cell.addEventListener("click", () => {
    playMove(Number(cell.dataset.cell));
  });
});

// Load the C WebAssembly engine
async function boot() {
  try {
    notice.textContent = "Loading game engine...";

    const module = await import("./game.js");
    const createGameModule = module.default;

    if (typeof createGameModule !== "function") {
      throw new Error("Could not find the WebAssembly module.");
    }

    wasm = await createGameModule();

    const requiredFunctions = [
      "_game_init",
      "_game_move",
      "_game_undo",
      "_game_cell",
      "_game_turn",
      "_game_result",
      "_game_xwins",
      "_game_owins",
      "_game_draws",
      "_game_move_count",
      "_game_move_position",
      "_game_move_player"
    ];

    const missing = requiredFunctions.filter(
      (name) => typeof wasm[name] !== "function"
    );

    if (missing.length > 0) {
      throw new Error("Missing C functions: " + missing.join(", "));
    }

    wasm._game_init(0);
    clearError();
  } catch (error) {
    showError(
      "Game engine failed to load. Check that game.js and game.wasm " +
      "are in this folder. Error: " + error.message
    );

    console.error("Game loading error:", error);
  }
}

function startGame(mode) {
  if (!wasm) {
    showError("The game is still loading or the engine failed. Check the error above.");
    return;
  }

  clearError();
  currentMode = mode;

  wasm._game_init(mode === "CPU" ? 1 : 0);

  home.classList.add("hidden");
  game.classList.remove("hidden");

  render();
}

function showHome() {
  game.classList.add("hidden");
  home.classList.remove("hidden");
}

function newRound() {
  if (!wasm) return;

  wasm._game_init(currentMode === "CPU" ? 1 : 0);
  render();
}

function playMove(position) {
  if (!wasm) return;

  if (wasm._game_result() !== 45) return;
  if (wasm._game_cell(position) !== 45) return;

  if (currentMode === "CPU" && wasm._game_turn() !== 88) return;

  wasm._game_move(position);
  render();
}

function undo() {
  if (!wasm) return;

  wasm._game_undo();
  render();
}

function render() {
  const result = char(wasm._game_result());
  const turn = char(wasm._game_turn());
  const cpu = currentMode === "CPU";

  $("modeLabel").textContent =
    cpu ? "PLAYER X VS COMPUTER O" : "TWO PLAYER MODE";

  $("oTitle").textContent = cpu ? "COMPUTER O" : "PLAYER O";

  $("xScore").textContent = wasm._game_xwins();
  $("oScore").textContent = wasm._game_owins();
  $("drawScore").textContent = wasm._game_draws();

  for (let i = 0; i < 9; i++) {
    const value = char(wasm._game_cell(i));
    const cell = cells[i];

    cell.textContent = value === "-" ? "" : value;
    cell.classList.toggle("o", value === "O");
    cell.disabled =
      value !== "-" ||
      result !== "-" ||
      (cpu && turn !== "X");
  }

  const turnPill = $("turnPill");
  const status = $("status");

  if (result === "X") {
    turnPill.textContent = "PLAYER X WINS!";
    status.textContent = "Congratulations! Player X wins this round.";
    turnPill.className = "turn-pill win-x";
  } else if (result === "O") {
    turnPill.textContent = cpu ? "COMPUTER WINS!" : "PLAYER O WINS!";
    status.textContent = cpu
      ? "The computer wins! Try another strategy."
      : "Congratulations! Player O wins this round.";
    turnPill.className = "turn-pill win-o";
  } else if (result === "D") {
    turnPill.textContent = "IT'S A DRAW!";
    status.textContent = "Well played! Nobody wins this round.";
    turnPill.className = "turn-pill draw";
  } else {
    turnPill.textContent = cpu
      ? (turn === "X" ? "YOUR TURN · X" : "COMPUTER'S TURN · O")
      : `YOUR TURN · ${turn}`;

    status.textContent =
      turn === "X"
        ? "Player X, it's your turn. Choose a square."
        : (cpu
            ? "The computer is thinking..."
            : "Player O, it's your turn. Choose a square.");

    turnPill.className =
      "turn-pill " + (turn === "X" ? "win-x" : "win-o");
  }

  const count = wasm._game_move_count();
  $("moveCount").textContent =
    `${count} ${count === 1 ? "MOVE" : "MOVES"}`;

  const history = $("history");
  history.replaceChildren();

  if (count === 0) {
    const li = document.createElement("li");
    li.className = "empty";
    li.textContent = "No moves yet. Start playing!";
    history.append(li);
  } else {
    for (let i = 0; i < count; i++) {
      const pos = wasm._game_move_position(i);
      const player = char(wasm._game_move_player(i));

      const li = document.createElement("li");
      const name =
        player === "X" ? "Player X" : (cpu ? "Computer" : "Player O");

      li.textContent = `${i + 1}. ${name} — Cell ${pos + 1}`;
      history.append(li);
    }
  }
}

boot();
