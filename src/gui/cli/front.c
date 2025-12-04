#include "front.h"

/**
 * @file front.c
 * @brief Основной файл фронтенда игры Tetris с использованием ncurses
 */

/**
 * @brief Главная функция программы
 * @return Код завершения программы
 */
int main() {
  startPoint();
  endwin();
  return 0;
}

/**
 * @brief Обрабатывает ввод с клавиатуры
 * @param key Код нажатой клавиши
 * @return Действие пользователя (UserAction_t)
 */
UserAction_t processKeyInput(int key) {
  UserAction_t user_action = Start;
  // bool hold = false;
  switch (key) {
    case KEY_UP:
      user_action = Up;
      break;
    case KEY_DOWN:
      user_action = Down;
      break;
    case KEY_LEFT:
      user_action = Left;
      break;
    case KEY_RIGHT:
      user_action = Right;
      break;
    case ' ':
      user_action = Action;
      break;
    case 'p':
    case 'P':
      user_action = Pause;
      break;
    case 'q':
    case 'Q':
      user_action = Terminate;
      break;
    case ENTER:
      user_action = Start;
      break;
    default:
      break;
  }
  return user_action;
}

/**
 * @brief Основная точка входа в игру, инициализирует и управляет игровым циклом
 */
void startPoint() {
  WINDOW *mainWin = initNcurses();
  WINDOW *nextFigWin = newwin(FIGURE_SIZE + 3, 18, 1, FIELD_WIDTH * 2 + 4);
  WINDOW *infoWin = newwin(15, 18, 8, FIELD_WIDTH * 2 + 4);
  nodelay(stdscr, TRUE);
  keypad(stdscr, TRUE);
  ExtendedGameInfo_t *game = gameStateExt();
  UserAction_t action = (UserAction_t)0;
  long long lastFallTime = getCurrentTime();
  while (action != Terminate) {
    GameInfo_t gameInfo = updateCurrentState();
    int key = getch();
    bool hold = (key != ERR);
    action = processKeyInput(key);
    userInput(action, hold);
    long long currentTime = getCurrentTime();
    if (currentTime - lastFallTime >= game->speed) {
      userInput(Down, true);
      lastFallTime = currentTime;
    }

    drawField(&gameInfo, mainWin);
    drawNextField(&gameInfo, nextFigWin);
    drawInfoField(&gameInfo, infoWin);
    wrefresh(mainWin);
    wrefresh(nextFigWin);
    wrefresh(infoWin);
    freeGameInfo(&gameInfo);
    napms(50);
  }
  cleanupGame(game);
  cleanupWindows(mainWin, nextFigWin, infoWin);
}

/**
 * @brief Инициализирует библиотеку ncurses
 * @return Указатель на главное игровое окно
 */
WINDOW *initNcurses() {
  setlocale(LC_ALL, "");
  initscr();
  cbreak();
  noecho();
  curs_set(0);
  start_color();
  init_pair(1, COLOR_CYAN, COLOR_BLACK);
  init_pair(2, COLOR_YELLOW, COLOR_BLACK);
  init_pair(3, COLOR_GREEN, COLOR_BLACK);
  init_pair(4, COLOR_WHITE, COLOR_BLACK);
  init_pair(5, COLOR_MAGENTA, COLOR_BLACK);
  init_pair(6, COLOR_WHITE, COLOR_BLACK);
  init_pair(7, COLOR_BLUE, COLOR_BLACK);
  init_pair(8, COLOR_RED, COLOR_BLACK);

  WINDOW *mainWin = newwin(FIELD_HEIGHT + 2, FIELD_WIDTH * 2 + 2, 1, 1);
  if (mainWin) {
    keypad(mainWin, TRUE);
    nodelay(mainWin, TRUE);
    srand(time(NULL));
  }
  return mainWin;
}

/**
 * @brief Отрисовывает игровое поле
 * @param gameInfo Указатель на структуру с игровой информацией
 * @param win Указатель на окно ncurses для отрисовки
 */
void drawField(GameInfo_t *gameInfo, WINDOW *win) {
  werase(win);
  box(win, 0, 0);
  mvwprintw(win, 0, (FIELD_WIDTH) / 2 + 2, "TETRIS");

  for (int y = 0; y < FIELD_HEIGHT; y++) {
    for (int x = 0; x < FIELD_WIDTH; x++) {
      if (gameInfo->field[y][x]) {
        wattron(win, COLOR_PAIR(gameInfo->field[y][x]));
        mvwaddch(win, y + 1, x * 2 + 1, ACS_CKBOARD);
        mvwaddch(win, y + 1, x * 2 + 2, ACS_CKBOARD);
        wattroff(win, COLOR_PAIR(gameInfo->field[y][x]));
      }
    }
  }

  if (gameInfo->pause == 1) mvwprintw(win, 1, (FIELD_WIDTH) / 2 + 2, "PAUSE");
  if (gameInfo->pause == 2)
    mvwprintw(win, 1, (FIELD_WIDTH) / 2 + 1, "GAME OVER");
}

/**
 * @brief Отрисовывает поле с следующей фигурой
 * @param gameInfo Указатель на структуру с игровой информацией
 * @param win Указатель на окно ncurses для отрисовки
 */
void drawNextField(GameInfo_t *gameInfo, WINDOW *win) {
  werase(win);
  box(win, 0, 0);
  mvwprintw(win, 0, 6, "NEXT");

  int start_x = (14 - FIGURE_SIZE * 2) / 2;

  for (int i = 0; i < FIGURE_SIZE; i++) {
    for (int j = 0; j < FIGURE_SIZE; j++) {
      if (gameInfo->next[i][j]) {
        wattron(win, COLOR_PAIR(gameInfo->next[i][j]));
        mvwaddch(win, i + 1, j * 2 + start_x, ACS_CKBOARD);
        mvwaddch(win, i + 1, j * 2 + start_x + 1, ACS_CKBOARD);
        wattroff(win, COLOR_PAIR(gameInfo->next[i][j]));
      }
    }
  }
  wrefresh(win);
}

/**
 * @brief Отрисовывает информационное поле (счет, уровень и т.д.)
 * @param gameInfo Указатель на структуру с игровой информацией
 * @param win Указатель на окно ncurses для отрисовки
 */
void drawInfoField(GameInfo_t *gameInfo, WINDOW *win) {
  werase(win);
  box(win, 0, 0);
  mvwprintw(win, 0, 6, "INFO");
  int line = 1;

  mvwprintw(win, line++, 2, "High: %6d", gameInfo->high_score);
  mvwprintw(win, line++, 2, "Score: %5d", gameInfo->score);
  mvwprintw(win, line++, 2, "Level: %5d", gameInfo->level);
  line++;
  mvwprintw(win, line++, 2, "Controls:");
  mvwprintw(win, line++, 3, "Enter - Start");
  mvwprintw(win, line++, 3, "<   > - Move");
  mvwprintw(win, line++, 3, "  V - Shift");
  mvwprintw(win, line++, 3, "Space - Action");
  mvwprintw(win, line++, 3, " P - Pause");
  mvwprintw(win, line++, 3, " Q - Exit");
}

/**
 * @brief Освобождает ресурсы окон ncurses
 * @param mainWin Главное игровое окно
 * @param nextFigWin Окно следующей фигуры
 * @param infoWin Информационное окно
 */
void cleanupWindows(WINDOW *mainWin, WINDOW *nextFigWin, WINDOW *infoWin) {
  if (nextFigWin) delwin(nextFigWin);
  if (infoWin) delwin(infoWin);
  if (mainWin) delwin(mainWin);
}