#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <ncurses.h>
#include <signal.h>
#include <sys/time.h>
#include <time.h>
#include <locale.h>

#define WIDTH 80
#define HEIGHT 25
#define PADDLE_SIZE 4
#define WIN_SCORE 5

#define MODE_2_PLAYER 1
#define MODE_VS_AI_EASY 2
#define MODE_VS_AI_MEDIUM 3
#define MODE_VS_AI_HARD 4
#define MODE_AI_VS_AI 5

#define COLOR_WALL 1
#define COLOR_NET 2
#define COLOR_PADDLE_LEFT 3
#define COLOR_PADDLE_RIGHT 4
#define COLOR_BALL 5
#define COLOR_SCORE 6
#define COLOR_MENU 7

int ballX, ballY;
int ballDirX = 1;
int ballDirY = 1;

int paddle1Y, paddle2Y;
int score1 = 0;
int score2 = 0;

int gameMode = 0;
int gamePaused = 0;
int gameSpeed = 40;

WINDOW *game_win;
WINDOW *menu_win;

int win_start_y, win_start_x;

void cleanup() {
    if (game_win != NULL) delwin(game_win);
    if (menu_win != NULL) delwin(menu_win);
    endwin();
    printf("\nGame ended. Goodbye!\n");
    exit(0);
}

void init_colors() {
    if (has_colors()) {
        start_color();
       
        init_pair(COLOR_WALL, COLOR_CYAN, COLOR_BLACK);
        init_pair(COLOR_NET, COLOR_YELLOW, COLOR_BLACK);
        init_pair(COLOR_PADDLE_LEFT, COLOR_GREEN, COLOR_BLACK);
        init_pair(COLOR_PADDLE_RIGHT, COLOR_RED, COLOR_BLACK);
        init_pair(COLOR_BALL, COLOR_WHITE, COLOR_BLACK);
        init_pair(COLOR_SCORE, COLOR_MAGENTA, COLOR_BLACK);
        init_pair(COLOR_MENU, COLOR_BLUE, COLOR_BLACK);
    }
}

void resetBall() {
    ballX = WIDTH / 2;
    ballY = HEIGHT / 2;
    ballDirX = (ballDirX > 0) ? 1 : -1;
    ballDirY = (rand() % 3) - 1;
    if (ballDirY == 0) ballDirY = 1;
}

void ai_move_easy() {
    static int delay = 0;
    delay++;
    if (delay > 3) {
        if (paddle2Y + PADDLE_SIZE/2 < ballY && paddle2Y < HEIGHT - PADDLE_SIZE - 2)
            paddle2Y++;
        else if (paddle2Y + PADDLE_SIZE/2 > ballY && paddle2Y > 1)
            paddle2Y--;
        delay = 0;
    }
}

void ai_move_medium() {
    if (rand() % 100 < 80) {
        if (paddle2Y + PADDLE_SIZE/2 < ballY && paddle2Y < HEIGHT - PADDLE_SIZE - 2)
            paddle2Y += 2;
        else if (paddle2Y + PADDLE_SIZE/2 > ballY && paddle2Y > 1)
            paddle2Y -= 2;
    }
}

void ai_move_hard() {
    int predictedY = ballY;
    int steps = (WIDTH - 4 - ballX) / abs(ballDirX);
    if (steps > 0 && steps < 20) {
        predictedY = ballY + (ballDirY * steps);
        while (predictedY < 1 || predictedY > HEIGHT - 2) {
            if (predictedY < 1) predictedY = 2 + (1 - predictedY);
            if (predictedY > HEIGHT - 2) predictedY = (HEIGHT - 3) - (predictedY - (HEIGHT - 2));
        }
    }
   
    if (paddle2Y + PADDLE_SIZE/2 < predictedY && paddle2Y < HEIGHT - PADDLE_SIZE - 2)
        paddle2Y += 2;
    else if (paddle2Y + PADDLE_SIZE/2 > predictedY && paddle2Y > 1)
        paddle2Y -= 2;
}

void ai_move_ai() {
    static int ai1_delay = 0, ai2_delay = 0;
   
    ai1_delay++;
    if (ai1_delay > 2) {
        if (paddle1Y + PADDLE_SIZE/2 < ballY && paddle1Y < HEIGHT - PADDLE_SIZE - 2)
            paddle1Y++;
        else if (paddle1Y + PADDLE_SIZE/2 > ballY && paddle1Y > 1)
            paddle1Y--;
        ai1_delay = 0;
    }
   
    ai2_delay++;
    if (ai2_delay > 2) {
        if (paddle2Y + PADDLE_SIZE/2 < ballY && paddle2Y < HEIGHT - PADDLE_SIZE - 2)
            paddle2Y++;
        else if (paddle2Y + PADDLE_SIZE/2 > ballY && paddle2Y > 1)
            paddle2Y--;
        ai2_delay = 0;
    }
}

void draw_menu() {
    werase(menu_win);
    wattron(menu_win, COLOR_PAIR(COLOR_MENU) | A_BOLD);
    box(menu_win, 0, 0);
    wattroff(menu_win, COLOR_PAIR(COLOR_MENU) | A_BOLD);
   
    wattron(menu_win, COLOR_PAIR(COLOR_WALL) | A_BOLD);
    mvwprintw(menu_win, 2, WIDTH/2 - 10, "=== PONG GAME ===");
    wattroff(menu_win, COLOR_PAIR(COLOR_WALL) | A_BOLD);
   
    mvwprintw(menu_win, 4, WIDTH/2 - 15, "==================================");
   
    wattron(menu_win, COLOR_PAIR(COLOR_PADDLE_LEFT) | A_BOLD);
    mvwprintw(menu_win, 6, WIDTH/2 - 12, "1. 2 Players");
    wattroff(menu_win, COLOR_PAIR(COLOR_PADDLE_LEFT) | A_BOLD);
   
    wattron(menu_win, COLOR_PAIR(COLOR_PADDLE_RIGHT) | A_BOLD);
    mvwprintw(menu_win, 7, WIDTH/2 - 12, "2. vs AI - Easy");
    mvwprintw(menu_win, 8, WIDTH/2 - 12, "3. vs AI - Medium");
    mvwprintw(menu_win, 9, WIDTH/2 - 12, "4. vs AI - Hard");
    wattroff(menu_win, COLOR_PAIR(COLOR_PADDLE_RIGHT) | A_BOLD);
   
    wattron(menu_win, COLOR_PAIR(COLOR_BALL) | A_BOLD);
    mvwprintw(menu_win, 10, WIDTH/2 - 12, "5. AI vs AI (Watch Mode)");
    wattroff(menu_win, COLOR_PAIR(COLOR_BALL) | A_BOLD);
   
    wattron(menu_win, COLOR_PAIR(COLOR_WALL) | A_BOLD);
    mvwprintw(menu_win, 11, WIDTH/2 - 12, "6. Exit");
    wattroff(menu_win, COLOR_PAIR(COLOR_WALL) | A_BOLD);
   
    mvwprintw(menu_win, 13, WIDTH/2 - 15, "==================================");
   
    wattron(menu_win, COLOR_PAIR(COLOR_SCORE) | A_BOLD);
    mvwprintw(menu_win, 15, WIDTH/2 - 20, ">> CONTROLS <<");
    wattroff(menu_win, COLOR_PAIR(COLOR_SCORE) | A_BOLD);
   
    wattron(menu_win, COLOR_PAIR(COLOR_PADDLE_LEFT));
    mvwprintw(menu_win, 16, WIDTH/2 - 20, "Left Player : W (Up) / S (Down)");
    wattroff(menu_win, COLOR_PAIR(COLOR_PADDLE_LEFT));
   
    wattron(menu_win, COLOR_PAIR(COLOR_PADDLE_RIGHT));
    mvwprintw(menu_win, 17, WIDTH/2 - 20, "Right Player: O (Up) / L (Down)");
    wattroff(menu_win, COLOR_PAIR(COLOR_PADDLE_RIGHT));
   
    mvwprintw(menu_win, 18, WIDTH/2 - 20, "P: Pause");
    mvwprintw(menu_win, 19, WIDTH/2 - 20, "Q: Quit");
    mvwprintw(menu_win, 20, WIDTH/2 - 20, "R: Restart");
    mvwprintw(menu_win, 21, WIDTH/2 - 20, "M: Main Menu");
   
    wattron(menu_win, A_BLINK);
    mvwprintw(menu_win, 23, WIDTH/2 - 15, "Select your option (1-6): ");
    wattroff(menu_win, A_BLINK);
   
    wrefresh(menu_win);
}

void draw_pause() {
    werase(menu_win);
    box(menu_win, 0, 0);
   
    wattron(menu_win, COLOR_PAIR(COLOR_WALL) | A_BOLD);
    mvwprintw(menu_win, HEIGHT/2 - 2, WIDTH/2 - 8, "[ GAME PAUSED ]");
    wattroff(menu_win, COLOR_PAIR(COLOR_WALL) | A_BOLD);
   
    mvwprintw(menu_win, HEIGHT/2, WIDTH/2 - 15, "Press P to continue");
   
    wattron(menu_win, COLOR_PAIR(COLOR_WALL));
    mvwprintw(menu_win, HEIGHT/2 + 2, WIDTH/2 - 15, "Press Q to quit");
    wattroff(menu_win, COLOR_PAIR(COLOR_WALL));
   
    wrefresh(menu_win);
}

void draw_game_over() {
    werase(menu_win);
    box(menu_win, 0, 0);
   
    wattron(menu_win, COLOR_PAIR(COLOR_SCORE) | A_BOLD);
    mvwprintw(menu_win, HEIGHT/2 - 3, WIDTH/2 - 10, "=== GAME OVER ===");
    wattroff(menu_win, COLOR_PAIR(COLOR_SCORE) | A_BOLD);
   
    mvwprintw(menu_win, HEIGHT/2 - 1, WIDTH/2 - 12, "==========================");
   
    if (gameMode == MODE_AI_VS_AI) {
        if (score1 > score2) {
            wattron(menu_win, COLOR_PAIR(COLOR_PADDLE_LEFT) | A_BOLD);
            mvwprintw(menu_win, HEIGHT/2 + 1, WIDTH/2 - 12, "[ Left AI Wins! ]");
            wattroff(menu_win, COLOR_PAIR(COLOR_PADDLE_LEFT) | A_BOLD);
        }
        else if (score2 > score1) {
            wattron(menu_win, COLOR_PAIR(COLOR_PADDLE_RIGHT) | A_BOLD);
            mvwprintw(menu_win, HEIGHT/2 + 1, WIDTH/2 - 12, "[ Right AI Wins! ]");
            wattroff(menu_win, COLOR_PAIR(COLOR_PADDLE_RIGHT) | A_BOLD);
        }
        else {
            mvwprintw(menu_win, HEIGHT/2 + 1, WIDTH/2 - 8, "[ Tie! ]");
        }
    } else {
        if (score1 > score2) {
            wattron(menu_win, COLOR_PAIR(COLOR_PADDLE_LEFT) | A_BOLD);
            mvwprintw(menu_win, HEIGHT/2 + 1, WIDTH/2 - 10, "[ Left Player Wins! ]");
            wattroff(menu_win, COLOR_PAIR(COLOR_PADDLE_LEFT) | A_BOLD);
        }
        else {
            wattron(menu_win, COLOR_PAIR(COLOR_PADDLE_RIGHT) | A_BOLD);
            mvwprintw(menu_win, HEIGHT/2 + 1, WIDTH/2 - 10, "[ Right Player Wins! ]");
            wattroff(menu_win, COLOR_PAIR(COLOR_PADDLE_RIGHT) | A_BOLD);
        }
    }
   
    wattron(menu_win, COLOR_PAIR(COLOR_SCORE));
    mvwprintw(menu_win, HEIGHT/2 + 3, WIDTH/2 - 8, "Final Score:");
    mvwprintw(menu_win, HEIGHT/2 + 4, WIDTH/2 - 5, "%d : %d", score1, score2);
    wattroff(menu_win, COLOR_PAIR(COLOR_SCORE));
   
    mvwprintw(menu_win, HEIGHT/2 + 6, WIDTH/2 - 20, "Press R: Play Again");
    mvwprintw(menu_win, HEIGHT/2 + 7, WIDTH/2 - 20, "Press M: Main Menu");
   
    wattron(menu_win, COLOR_PAIR(COLOR_WALL));
    mvwprintw(menu_win, HEIGHT/2 + 8, WIDTH/2 - 20, "Press Q: Quit");
    wattroff(menu_win, COLOR_PAIR(COLOR_WALL));
   
    wrefresh(menu_win);
}

void draw() {
    int y;
   
    werase(game_win);
   
    wattron(game_win, COLOR_PAIR(COLOR_WALL) | A_BOLD);
    box(game_win, 0, 0);
    wattroff(game_win, COLOR_PAIR(COLOR_WALL) | A_BOLD);
   
    wattron(game_win, COLOR_PAIR(COLOR_NET));
    for (y = 1; y < HEIGHT - 1; y++) {
        if (y % 2 == 0) {
            mvwprintw(game_win, y, WIDTH / 2, "+");
        } else {
            mvwprintw(game_win, y, WIDTH / 2, "|");
        }
    }
    wattroff(game_win, COLOR_PAIR(COLOR_NET));
   
    wattron(game_win, COLOR_PAIR(COLOR_SCORE) | A_BOLD);
    mvwprintw(game_win, 0, WIDTH/2 - 8, "[ %d : %d ]", score1, score2);
    wattroff(game_win, COLOR_PAIR(COLOR_SCORE) | A_BOLD);
   
    wattron(game_win, COLOR_PAIR(COLOR_BALL) | A_BOLD);
    mvwprintw(game_win, ballY, ballX, "O");
    wattroff(game_win, COLOR_PAIR(COLOR_BALL) | A_BOLD);
   
    wattron(game_win, COLOR_PAIR(COLOR_PADDLE_LEFT) | A_BOLD);
    for (y = 0; y < PADDLE_SIZE; y++) {
        mvwprintw(game_win, paddle1Y + y, 2, "|");
    }
    wattroff(game_win, COLOR_PAIR(COLOR_PADDLE_LEFT) | A_BOLD);
   
    wattron(game_win, COLOR_PAIR(COLOR_PADDLE_RIGHT) | A_BOLD);
    for (y = 0; y < PADDLE_SIZE; y++) {
        mvwprintw(game_win, paddle2Y + y, WIDTH - 3, "|");
    }
    wattroff(game_win, COLOR_PAIR(COLOR_PADDLE_RIGHT) | A_BOLD);
   
    move(0, 0);
    clrtoeol();
    move(1, 0);
    clrtoeol();
   
    wattron(stdscr, COLOR_PAIR(COLOR_WALL) | A_BOLD);
    mvprintw(win_start_y - 1, win_start_x + 2, "PONG");
    wattroff(stdscr, COLOR_PAIR(COLOR_WALL) | A_BOLD);
   
    switch(gameMode) {
        case MODE_2_PLAYER:
            wattron(stdscr, COLOR_PAIR(COLOR_PADDLE_LEFT));
            mvprintw(win_start_y - 1, win_start_x + 10, "Mode: 2 Players");
            wattroff(stdscr, COLOR_PAIR(COLOR_PADDLE_LEFT));
            break;
        case MODE_VS_AI_EASY:
            wattron(stdscr, COLOR_PAIR(COLOR_PADDLE_RIGHT));
            mvprintw(win_start_y - 1, win_start_x + 10, "Mode: vs AI - Easy");
            wattroff(stdscr, COLOR_PAIR(COLOR_PADDLE_RIGHT));
            break;
        case MODE_VS_AI_MEDIUM:
            wattron(stdscr, COLOR_PAIR(COLOR_PADDLE_RIGHT));
            mvprintw(win_start_y - 1, win_start_x + 10, "Mode: vs AI - Medium");
            wattroff(stdscr, COLOR_PAIR(COLOR_PADDLE_RIGHT));
            break;
        case MODE_VS_AI_HARD:
            wattron(stdscr, COLOR_PAIR(COLOR_PADDLE_RIGHT));
            mvprintw(win_start_y - 1, win_start_x + 10, "Mode: vs AI - Hard");
            wattroff(stdscr, COLOR_PAIR(COLOR_PADDLE_RIGHT));
            break;
        case MODE_AI_VS_AI:
            wattron(stdscr, COLOR_PAIR(COLOR_BALL));
            mvprintw(win_start_y - 1, win_start_x + 10, "Mode: AI vs AI (Watch Mode)");
            wattroff(stdscr, COLOR_PAIR(COLOR_BALL));
            break;
    }
   
    mvprintw(win_start_y + HEIGHT + 1, win_start_x,
             "W/S (Left)  O/L (Right)  P:Pause  Q:Quit  R:Restart  M:Menu");
   
    wrefresh(game_win);
    refresh();
}

void input() {
    int ch = getch();
   
    if (ch != ERR) {
        switch(ch) {
            case 'w': case 'W': case KEY_UP:
                if (gameMode == MODE_2_PLAYER || gameMode == MODE_VS_AI_EASY ||
                    gameMode == MODE_VS_AI_MEDIUM || gameMode == MODE_VS_AI_HARD) {
                    if (paddle1Y > 1) paddle1Y--;
                }
                break;
            case 's': case 'S': case KEY_DOWN:
                if (gameMode == MODE_2_PLAYER || gameMode == MODE_VS_AI_EASY ||
                    gameMode == MODE_VS_AI_MEDIUM || gameMode == MODE_VS_AI_HARD) {
                    if (paddle1Y < HEIGHT - PADDLE_SIZE - 2) paddle1Y++;
                }
                break;
           
            case 'o': case 'O':
                if (gameMode == MODE_2_PLAYER) {
                    if (paddle2Y > 1) paddle2Y--;
                }
                break;
            case 'l': case 'L':
                if (gameMode == MODE_2_PLAYER) {
                    if (paddle2Y < HEIGHT - PADDLE_SIZE - 2) paddle2Y++;
                }
                break;
           
            case 'p': case 'P':
                gamePaused = !gamePaused;
                if (gamePaused) draw_pause();
                break;
            case 'q': case 'Q':
                cleanup();
                break;
            case 'r': case 'R':
                score1 = 0;
                score2 = 0;
                resetBall();
                paddle1Y = HEIGHT / 2 - PADDLE_SIZE / 2;
                paddle2Y = HEIGHT / 2 - PADDLE_SIZE / 2;
                break;
            case 'm': case 'M':
                score1 = 0;
                score2 = 0;
                gameMode = 0;
                break;
        }
    }
}

void update() {
    if (gamePaused) return;
   
    ballX += ballDirX;
    ballY += ballDirY;
   
    if (gameMode == MODE_VS_AI_EASY) {
        ai_move_easy();
    } else if (gameMode == MODE_VS_AI_MEDIUM) {
        ai_move_medium();
    } else if (gameMode == MODE_VS_AI_HARD) {
        ai_move_hard();
    } else if (gameMode == MODE_AI_VS_AI) {
        ai_move_ai();
    }
   
    if (ballY <= 1 || ballY >= HEIGHT - 2) {
        ballDirY *= -1;
        beep();
    }
   
    if (ballX == 3 && ballY >= paddle1Y && ballY < paddle1Y + PADDLE_SIZE) {
        int hitPos = ballY - paddle1Y;
        ballDirY = (hitPos - PADDLE_SIZE/2);
        if (ballDirY == 0) ballDirY = 1;
        if (ballDirY > 2) ballDirY = 2;
        if (ballDirY < -2) ballDirY = -2;
        ballDirX = 1;
        beep();
    }
   
    if (ballX == WIDTH - 4 && ballY >= paddle2Y && ballY < paddle2Y + PADDLE_SIZE) {
        int hitPos = ballY - paddle2Y;
        ballDirY = (hitPos - PADDLE_SIZE/2);
        if (ballDirY == 0) ballDirY = 1;
        if (ballDirY > 2) ballDirY = 2;
        if (ballDirY < -2) ballDirY = -2;
        ballDirX = -1;
        beep();
    }
   
    if (ballX <= 0) {
        score2++;
        resetBall();
        ballDirX = -1;
        beep();
    }
    if (ballX >= WIDTH - 1) {
        score1++;
        resetBall();
        ballDirX = 1;
        beep();
    }
}

int main() {
    int max_y, max_x;
   
    setlocale(LC_ALL, "");
    srand(time(NULL));
   
    initscr();
   
    if (!has_colors()) {
        endwin();
        printf("Your terminal does not support color.\n");
        return 1;
    }
   
    init_colors();
   
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);
    curs_set(0);
   
    signal(SIGINT, cleanup);
    signal(SIGTERM, cleanup);
   
    getmaxyx(stdscr, max_y, max_x);
   
    win_start_y = (max_y - HEIGHT) / 2;
    win_start_x = (max_x - WIDTH) / 2;
   
    if (win_start_y < 1) win_start_y = 1;
    if (win_start_x < 1) win_start_x = 1;
   
    game_win = newwin(HEIGHT, WIDTH, win_start_y, win_start_x);
    menu_win = newwin(HEIGHT, WIDTH, win_start_y, win_start_x);
   
    if (game_win == NULL || menu_win == NULL) {
        endwin();
        printf("Error creating game window\n");
        return 1;
    }
   
    while(1) {
        while (gameMode == 0) {
            draw_menu();
            nodelay(stdscr, FALSE);
            int choice = getch();
           
            if (choice >= '1' && choice <= '6') {
                gameMode = choice - '0';
                if (gameMode == 6) cleanup();
               
                score1 = 0;
                score2 = 0;
                paddle1Y = HEIGHT / 2 - PADDLE_SIZE / 2;
                paddle2Y = HEIGHT / 2 - PADDLE_SIZE / 2;
                resetBall();
                ballDirX = (rand() % 2) ? 1 : -1;
            }
        }
       
        nodelay(stdscr, TRUE);
        while (score1 < WIN_SCORE && score2 < WIN_SCORE && gameMode != 0) {
            input();
            update();
            draw();
            usleep(gameSpeed * 1000);
        }
       
        if (score1 >= WIN_SCORE || score2 >= WIN_SCORE) {
            nodelay(stdscr, FALSE);
            draw_game_over();
           
            int choice = getch();
            if (choice == 'r' || choice == 'R') {
                score1 = 0;
                score2 = 0;
                paddle1Y = HEIGHT / 2 - PADDLE_SIZE / 2;
                paddle2Y = HEIGHT / 2 - PADDLE_SIZE / 2;
                resetBall();
            } else if (choice == 'm' || choice == 'M') {
                gameMode = 0;
            } else if (choice == 'q' || choice == 'Q') {
                cleanup();
            }
        }
    }
   
    cleanup();
    return 0;
}
