#include <stdlib.h>
#include <string.h>

/* LINKED LIST: MOVE HISTORY */
typedef struct Move {
    int position;
    char player;
    struct Move *next;
} Move;

static Move *historyHead = NULL;
static Move *historyTail = NULL;
static int moveCount = 0;

/* BINARY TREE: LEFT CHILD = FIRST CHILD, RIGHT = NEXT SIBLING */
typedef struct GameNode {
    char board[9];
    char turn;
    int move;
    struct GameNode *left;
    struct GameNode *right;
} GameNode;

/* GAME STATE */
static char board[9];
static char turn = 'X';
static char mode[10] = "PVP";
static int xWins = 0, oWins = 0, draws = 0;
static int roundScored = 0;

static void addMove(int position, char player) {
    Move *m = (Move *)malloc(sizeof(Move));
    if (!m) return;
    m->position = position;
    m->player = player;
    m->next = NULL;
    if (!historyHead) historyHead = historyTail = m;
    else { historyTail->next = m; historyTail = m; }
    moveCount++;
}

static void removeLastMove(void) {
    Move *temp;
    if (!historyHead) return;
    if (historyHead == historyTail) {
        free(historyHead);
        historyHead = historyTail = NULL;
    } else {
        temp = historyHead;
        while (temp->next != historyTail) temp = temp->next;
        free(historyTail);
        historyTail = temp;
        historyTail->next = NULL;
    }
    moveCount--;
}

static void clearHistory(void) {
    Move *temp;
    while (historyHead) {
        temp = historyHead;
        historyHead = historyHead->next;
        free(temp);
    }
    historyTail = NULL;
    moveCount = 0;
}

static char checkWinner(const char b[]) {
    static const int lines[8][3] = {
        {0,1,2},{3,4,5},{6,7,8},{0,3,6},
        {1,4,7},{2,5,8},{0,4,8},{2,4,6}
    };
    int i;
    for (i = 0; i < 8; i++) {
        if (b[lines[i][0]] != '-' &&
            b[lines[i][0]] == b[lines[i][1]] &&
            b[lines[i][1]] == b[lines[i][2]])
            return b[lines[i][0]];
    }
    for (i = 0; i < 9; i++) if (b[i] == '-') return '-';
    return 'D';
}

static GameNode *createNode(const char b[], char nextTurn, int move) {
    GameNode *node = (GameNode *)malloc(sizeof(GameNode));
    if (!node) return NULL;
    memcpy(node->board, b, 9);
    node->turn = nextTurn;
    node->move = move;
    node->left = node->right = NULL;
    return node;
}

static void buildTree(GameNode *node) {
    int i;
    char nextBoard[9];
    GameNode *child, *lastChild = NULL;
    if (!node || checkWinner(node->board) != '-') return;

    for (i = 0; i < 9; i++) {
        if (node->board[i] == '-') {
            memcpy(nextBoard, node->board, 9);
            nextBoard[i] = node->turn;
            child = createNode(nextBoard, node->turn == 'X' ? 'O' : 'X', i);
            if (!child) continue;
            if (!node->left) node->left = child;
            else lastChild->right = child;
            lastChild = child;
            buildTree(child);
        }
    }
}

static int minimax(GameNode *node, int depth) {
    int result = checkWinner(node->board);
    int best, value;
    GameNode *child;
    if (result == 'O') return 10 - depth;
    if (result == 'X') return depth - 10;
    if (result == 'D') return 0;

    if (node->turn == 'O') {
        best = -1000;
        for (child = node->left; child; child = child->right) {
            value = minimax(child, depth + 1);
            if (value > best) best = value;
        }
    } else {
        best = 1000;
        for (child = node->left; child; child = child->right) {
            value = minimax(child, depth + 1);
            if (value < best) best = value;
        }
    }
    return best;
}

/* Free each sibling exactly once, then recursively free its descendants. */
static void freeTree(GameNode *node) {
    GameNode *child, *next;
    if (!node) return;
    child = node->left;
    while (child) {
        next = child->right;
        child->right = NULL;
        freeTree(child);
        child = next;
    }
    free(node);
}

static int computerMove(void) {
    GameNode *root = createNode(board, 'O', -1);
    GameNode *child;
    int bestScore = -1000, score, bestMove = -1;
    if (!root) return -1;
    buildTree(root);
    for (child = root->left; child; child = child->right) {
        score = minimax(child, 1);
        if (score > bestScore) {
            bestScore = score;
            bestMove = child->move;
        }
    }
    freeTree(root);
    return bestMove;
}

static void scoreRound(char result) {
    if (result == '-' || roundScored) return;
    if (result == 'X') xWins++;
    else if (result == 'O') oWins++;
    else if (result == 'D') draws++;
    roundScored = 1;
}

static void makeMove(int position) {
    char result;
    int aiPosition;
    if (position < 0 || position > 8 || board[position] != '-' ||
        checkWinner(board) != '-') return;

    board[position] = turn;
    addMove(position, turn);
    turn = turn == 'X' ? 'O' : 'X';
    result = checkWinner(board);
    scoreRound(result);

    if (result == '-' && strcmp(mode, "CPU") == 0 && turn == 'O') {
        aiPosition = computerMove();
        if (aiPosition >= 0 && aiPosition < 9 && board[aiPosition] == '-') {
            board[aiPosition] = 'O';
            addMove(aiPosition, 'O');
            turn = 'X';
        }
        scoreRound(checkWinner(board));
    }
}

static void undoMove(void) {
    Move *last;
    char result;
    if (!moveCount) return;

    if (roundScored) {
        result = checkWinner(board);
        if (result == 'X') xWins--;
        else if (result == 'O') oWins--;
        else if (result == 'D') draws--;
        roundScored = 0;
    }

    last = historyTail;
    if (strcmp(mode, "CPU") == 0 && last && last->player == 'O') {
        board[last->position] = '-';
        turn = last->player;
        removeLastMove();
        if (historyTail) {
            last = historyTail;
            board[last->position] = '-';
            turn = last->player;
            removeLastMove();
        }
    } else {
        board[last->position] = '-';
        turn = last->player;
        removeLastMove();
    }
}

static void newGame(const char *newMode) {
    int i;
    clearHistory();
    for (i = 0; i < 9; i++) board[i] = '-';
    strcpy(mode, (newMode && strcmp(newMode, "CPU") == 0) ? "CPU" : "PVP");
    turn = 'X';
    roundScored = 0;
}

/* WEBASSEMBLY API: functions called by the JavaScript frontend */
__attribute__((visibility("default"))) void game_init(int cpuMode) {
    newGame(cpuMode ? "CPU" : "PVP");
}
__attribute__((visibility("default"))) void game_move(int position) {
    makeMove(position);
}
__attribute__((visibility("default"))) void game_undo(void) {
    undoMove();
}
__attribute__((visibility("default"))) int game_cell(int index) {
    return (index >= 0 && index < 9) ? (int)board[index] : 0;
}
__attribute__((visibility("default"))) int game_turn(void) { return (int)turn; }
__attribute__((visibility("default"))) int game_result(void) { return (int)checkWinner(board); }
__attribute__((visibility("default"))) int game_xwins(void) { return xWins; }
__attribute__((visibility("default"))) int game_owins(void) { return oWins; }
__attribute__((visibility("default"))) int game_draws(void) { return draws; }
__attribute__((visibility("default"))) int game_is_cpu(void) { return strcmp(mode, "CPU") == 0; }
__attribute__((visibility("default"))) int game_move_count(void) { return moveCount; }
__attribute__((visibility("default"))) int game_move_position(int index) {
    Move *m = historyHead;
    int i = 0;
    while (m && i < index) { m = m->next; i++; }
    return m ? m->position : -1;
}
__attribute__((visibility("default"))) int game_move_player(int index) {
    Move *m = historyHead;
    int i = 0;
    while (m && i < index) { m = m->next; i++; }
    return m ? (int)m->player : 0;
}
