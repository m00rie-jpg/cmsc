/*
 * SUNGKA - a two-player Filipino board game
 * CMSC 11 Final Project
 *
 * Compile: gcc sungka.c -o sungka -lncurses
 * Run:     ./sungka
 */
#include <ncurses.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#define PITS 16  /* 14 houses + 2 heads */
#define HOUSES 7 /* houses per player */
#define START_SHELLS 7
#define P1_HEAD 7
#define P2_HEAD 15
#define NAME_LEN 13 /* 12 letters + '\0' */

#define DELAY_MS 220 /* animation speed: bigger = slower */
#define MIN_ROWS 22
#define MIN_COLS 78
#define MSG_ROW 18
#define NONE -1 /* no house is highlighted */

#define C_P1 1 /* color pair numbers */
#define C_P2 2
#define C_BOX 3
#define C_TITLE 4
#define C_ERROR 5
#define C_SHELL1 6   /* P1 (bottom) shells */
#define C_SHELL2 7   /* P2 (top) shells    */
#define C_BOXSHELL 8 /* shells hidden in the mystery box */

int boxPos = 0; /* house that holds the mystery box */

/* ---------- small helpers ---------- */

int headOf(int player)
{
    return (player == 0) ? P1_HEAD : P2_HEAD;
}

int firstHouseOf(int player)
{
    return (player == 0) ? 0 : 8;
}

int shellsOnSide(const int board[], int player)
{
    int i, total = 0;

    for (i = 0; i < HOUSES; i++)
        total += board[firstHouseOf(player) + i];
    return total;
}

void initBoard(int board[])
{
    int i;

    for (i = 0; i < PITS; i++)
        board[i] = START_SHELLS;
    board[P1_HEAD] = 0;
    board[P2_HEAD] = 0;
}

/* hides the box in a random house, but not in "avoid" */
void moveBox(int avoid)
{
    do
        boxPos = rand() % PITS;
    while (boxPos == P1_HEAD || boxPos == P2_HEAD || boxPos == avoid);
}

/* ---------- drawing ---------- */

void initColors(void)
{
    if (!has_colors())
        return;

    start_color();
    init_pair(C_P1, COLOR_CYAN, COLOR_BLACK);
    init_pair(C_P2, COLOR_YELLOW, COLOR_BLACK);
    init_pair(C_BOX, COLOR_MAGENTA, COLOR_BLACK);
    init_pair(C_TITLE, COLOR_GREEN, COLOR_BLACK);
    init_pair(C_ERROR, COLOR_RED, COLOR_BLACK);
    init_pair(C_SHELL1, COLOR_CYAN, COLOR_BLACK);
    init_pair(C_SHELL2, COLOR_YELLOW, COLOR_BLACK);
    init_pair(C_BOXSHELL, COLOR_GREEN, COLOR_BLACK);
}

/* draws shells as circles ("o") in a grid, in the given colour pair;
   "+" means there are more than fit */
void drawShells(int y, int x, int width, int height, int count, int pair)
{
    int i;

    attron(COLOR_PAIR(pair) | A_BOLD);
    for (i = 0; i < count && i < width * height; i++)
        mvaddch(y + i / width, x + i % width, 'o');
    attroff(COLOR_PAIR(pair) | A_BOLD);

    if (count > width * height)
        mvaddch(y + height - 1, x + width - 1, '+');
}

void drawBox(int y, int x, int height, int width)
{
    mvhline(y, x + 1, '-', width - 2);
    mvhline(y + height - 1, x + 1, '-', width - 2);
    mvvline(y + 1, x, '|', height - 2);
    mvvline(y + 1, x + width - 1, '|', height - 2);
    mvaddch(y, x, '.');
    mvaddch(y, x + width - 1, '.');
    mvaddch(y + height - 1, x, '\'');
    mvaddch(y + height - 1, x + width - 1, '\'');
}

void drawHouse(int y, int x, int shells, int highlight, int pair)
{
    if (highlight)
        attron(A_REVERSE | A_BOLD);
    drawBox(y, x, 5, 7);
    drawShells(y + 1, x + 1, 5, 3, shells, pair);
    attroff(A_REVERSE | A_BOLD);
}

void drawHead(int x, int shells, int highlight, int pair)
{
    if (highlight)
        attron(A_REVERSE | A_BOLD);
    drawBox(4, x, 11, 9);
    drawShells(5, x + 1, 7, 9, shells, pair);
    attroff(A_REVERSE | A_BOLD);
}

void drawBoard(const int board[], char names[][NAME_LEN], int active)
{
    int i, x, top, bottom;

    erase();
    attron(COLOR_PAIR(C_TITLE) | A_BOLD);
    mvprintw(0, 34, "= SUNGKA =");
    attroff(COLOR_PAIR(C_TITLE) | A_BOLD);
    mvprintw(0, 59, "H = help  Q = quit");

    attron(COLOR_PAIR(C_P2));
    mvprintw(2, 0, "%s (top, head on the right)", names[1]);
    attroff(COLOR_PAIR(C_P2));
    attron(COLOR_PAIR(C_P1));
    mvprintw(16, 0, "%s (bottom, head on the left)", names[0]);
    attroff(COLOR_PAIR(C_P1));

    for (i = 0; i < HOUSES; i++)
    {
        x = 11 + i * 8;
        top = 8 + i;    /* P2 houses go left to right */
        bottom = 6 - i; /* P1 houses go right to left */

        mvprintw(3, x + 3, "%d", i + 1);
        attron(COLOR_PAIR(C_P2));
        drawHouse(4, x, board[top], top == active, C_SHELL2);
        attron(COLOR_PAIR(C_P1));
        drawHouse(10, x, board[bottom], bottom == active, C_SHELL1);
        attroff(COLOR_PAIR(C_P1));

        attron(COLOR_PAIR(C_BOX) | A_BOLD);
        if (top == boxPos)
            mvaddch(4, x + 3, '?');
        if (bottom == boxPos)
            mvaddch(10, x + 3, '?');
        attroff(COLOR_PAIR(C_BOX) | A_BOLD);
        mvprintw(15, x + 3, "%d", HOUSES - i);
    }

    attron(COLOR_PAIR(C_P1));
    drawHead(0, board[P1_HEAD], active == P1_HEAD, C_SHELL1);
    attron(COLOR_PAIR(C_P2));
    drawHead(68, board[P2_HEAD], active == P2_HEAD, C_SHELL2);
    attroff(COLOR_PAIR(C_P2));
}

/* redraws the board with a message, then pauses */
void animate(const int board[], char names[][NAME_LEN], int active,
             const char message[])
{
    drawBoard(board, names, active);
    mvprintw(MSG_ROW, 0, "%s", message);
    refresh();
    napms(DELAY_MS);
}

void showNotice(const char message[])
{
    mvprintw(MSG_ROW + 1, 0, "%s  (press any key)", message);
    refresh();
    flushinp();
    getch();
}

void showInstructions(void)
{
    const char *lines[] = {
        "===== HOW TO PLAY =====",
        "",
        "Goal: collect the most shells in your head.",
        "Player 1: bottom row, left head. Player 2: top row, right head.",
        "",
        "1. Press 1-7 to pick up the shells from one of your houses.",
        "2. They drop one by one, skipping your opponent's head.",
        "3. Last shell in your head: go again.",
        "4. Last shell in a house with shells: pick them up and continue.",
        "5. Last shell in an empty house: your turn ends.",
        "6. If that house is yours and the opposite one has shells: CAPTURE.",
        "",
        "MYSTERY BOX (?): end your turn on it (without a capture) to open it.",
        "  Bonus: take up to 3 shells     Penalty: give up to 3 shells",
        "  Extra turn                     Swap heads (rare)",
        "  Empty box",
        "",
        "During your turn: H = instructions, Q = quit"};
    int count = sizeof(lines) / sizeof(lines[0]);
    int i;

    erase();
    for (i = 0; i < count; i++)
        mvprintw(i, 0, "%s", lines[i]);
    mvprintw(count + 1, 0, "Press any key to continue...");
    refresh();
    flushinp();
    getch();
}

/* ---------- input ---------- */

void askName(int row, int player, char name[])
{
    mvprintw(row, 0, "Name of Player %d: ", player + 1);
    echo();
    getnstr(name, NAME_LEN - 1);
    noecho();

    if (strlen(name) == 0)
        strcpy(name, (player == 0) ? "Player 1" : "Player 2");
}

/* returns a board position, or NONE if the player quits */
int chooseHouse(const int board[], char names[][NAME_LEN], int player)
{
    int key, pos;
    const char *error = "";

    while (1)
    {
        drawBoard(board, names, NONE);
        mvprintw(MSG_ROW, 0, "%s, choose a house (1-7): ",
                 names[player]);
        attron(COLOR_PAIR(C_ERROR));
        mvprintw(MSG_ROW + 1, 0, "%s", error);
        attroff(COLOR_PAIR(C_ERROR));
        refresh();

        flushinp(); /* ignore keys pressed during animation */
        key = getch();

        if (key == 'q' || key == 'Q')
            return NONE;

        if (key == 'h' || key == 'H')
        {
            showInstructions();
            continue;
        }

        if (key < '1' || key > '7')
        {
            error = "Press a number from 1 to 7.";
            continue;
        }

        pos = firstHouseOf(player) + (key - '1');
        if (board[pos] > 0)
            return pos;

        error = "That house is empty. Pick another one.";
    }
}

/* ---------- game rules ---------- */

/* sows the shells from pos; returns where the last shell landed */
int sowShells(int board[], char names[][NAME_LEN], int player, int pos)
{
    int hand = board[pos];
    int skip = headOf(1 - player); /* opponent's head */
    char message[80];

    board[pos] = 0;
    sprintf(message, "%s picks up %d shells.", names[player], hand);
    animate(board, names, pos, message);

    while (hand > 0)
    {
        pos = (pos + 1) % PITS;
        if (pos == skip)
            continue;

        board[pos]++;
        hand--;
        sprintf(message, "Shells in hand: %d", hand);
        animate(board, names, pos, message);

        /* relay: last shell hit a house that already had shells */
        if (hand == 0 && pos != headOf(player) && board[pos] > 1)
        {
            hand = board[pos];
            board[pos] = 0;
            sprintf(message, "Picking up %d shells again!", hand);
            animate(board, names, pos, message);
        }
    }
    return pos;
}

/* last shell on your own empty house takes the opposite shells;
   returns 1 if there was a capture, 0 if not */
int tryCapture(int board[], char names[][NAME_LEN], int player, int pos)
{
    int first = firstHouseOf(player);
    int opposite = 14 - pos;
    int taken;
    char message[80];

    if (pos < first || pos >= first + HOUSES || board[opposite] == 0)
        return 0;

    taken = board[opposite] + 1;
    sprintf(message, "CAPTURE! %s gets %d shells.", names[player], taken);
    animate(board, names, opposite, message);

    board[headOf(player)] += taken;
    board[opposite] = 0;
    board[pos] = 0;

    drawBoard(board, names, headOf(player));
    mvprintw(MSG_ROW, 0, "%s", message);
    showNotice("Nice capture!");
    return 1;
}

/* opens the box; returns 1 if the player gets an extra turn */
int openBox(int board[], char names[][NAME_LEN], int player, int pos)
{
    const char *frames[] = {"[ ? ]", "[ ?!]", "[!?!]", "\\ * /"};
    int mine = headOf(player);
    int theirs = headOf(1 - player);
    int roll = rand() % 10;
    int extra = 0;
    int i, amount, temp;
    char message[80];

    for (i = 0; i < 8; i++)
    {
        sprintf(message, "Opening the mystery box... %s", frames[i % 4]);
        animate(board, names, pos, message);
    }

    if (roll < 3) /* 30%: bonus */
    {
        amount = (board[theirs] < 3) ? board[theirs] : 3;
        board[theirs] -= amount;
        board[mine] += amount;
        sprintf(message, "BONUS! %s takes %d shells.", names[player], amount);
    }
    else if (roll < 5) /* 20%: penalty */
    {
        amount = (board[mine] < 3) ? board[mine] : 3;
        board[mine] -= amount;
        board[theirs] += amount;
        sprintf(message, "PENALTY! %s gives %d shells.", names[player], amount);
    }
    else if (roll < 7) /* 20%: extra turn */
    {
        extra = 1;
        sprintf(message, "EXTRA TURN for %s!", names[player]);
    }
    else if (roll < 8) /* 10%: swap */
    {
        temp = board[mine];
        board[mine] = board[theirs];
        board[theirs] = temp;
        sprintf(message, "SWAP! The heads trade shells.");
    }
    else /* 20%: nothing */
    {
        sprintf(message, "The box is empty.");
    }

    moveBox(pos);
    drawBoard(board, names, NONE);
    mvprintw(MSG_ROW, 0, "%s", message);
    showNotice("The box moved to a new house.");
    return extra;
}

void playGame(int board[], char names[][NAME_LEN])
{
    int player = 0;
    int pos;

    while (shellsOnSide(board, 0) + shellsOnSide(board, 1) > 0)
    {
        if (shellsOnSide(board, player) == 0)
        {
            drawBoard(board, names, NONE);
            mvprintw(MSG_ROW, 0, "%s has no moves. Turn passed.",
                     names[player]);
            showNotice("");
            player = 1 - player;
            continue;
        }

        pos = chooseHouse(board, names, player);
        if (pos == NONE)
            return;

        pos = sowShells(board, names, player, pos);

        if (pos == headOf(player))
        {
            drawBoard(board, names, pos);
            showNotice("Last shell landed in your head. Go again!");
            continue;
        }

        if (!tryCapture(board, names, player, pos) && pos == boxPos && openBox(board, names, player, pos))
            continue; /* extra turn */

        player = 1 - player;
    }

    drawBoard(board, names, NONE);
    if (board[P1_HEAD] > board[P2_HEAD])
        mvprintw(MSG_ROW, 0, "GAME OVER - %s wins!", names[0]);
    else if (board[P2_HEAD] > board[P1_HEAD])
        mvprintw(MSG_ROW, 0, "GAME OVER - %s wins!", names[1]);
    else
        mvprintw(MSG_ROW, 0, "GAME OVER - It's a draw!");
    showNotice("Thanks for playing!");
}

int main(void)
{
    int board[PITS];
    char names[2][NAME_LEN];
    int rows, cols;

    initscr();
    cbreak();
    noecho();
    srand(time(NULL));
    initColors();

    getmaxyx(stdscr, rows, cols);
    if (rows < MIN_ROWS || cols < MIN_COLS)
    {
        endwin();
        printf("Please enlarge the terminal to at least %d x %d.\n",
               MIN_COLS, MIN_ROWS);
        return 1;
    }

    showInstructions();
    erase();
    mvprintw(0, 0, "===== SUNGKA =====");
    askName(2, 0, names[0]);
    askName(3, 1, names[1]);

    curs_set(0);
    initBoard(board);
    moveBox(NONE);
    playGame(board, names);

    endwin();
    return 0;
}
