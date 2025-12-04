#include "tetris_backend.h"

/**
 * @file tetris_backend.c
 * @brief Основной файл бэкенда игры Tetris
 */

/**
 * @brief Обновляет текущее состояние игры
 * @return Структура с текущим состоянием игры
 */
GameInfo_t updateCurrentState() {
  ExtendedGameInfo_t* game = gameStateExt();
  GameInfo_t gameInfo = {0};

  if (!game) {
    return gameInfo;
  }
  freeGameInfo(&gameInfo);
  gameInfo.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);
  copyMatrix(gameInfo.field, game->field, FIELD_HEIGHT, FIELD_WIDTH);
  gameInfo.next = createMatrix(FIGURE_SIZE, FIGURE_SIZE);
  copyMatrix(gameInfo.next, game->next, FIGURE_SIZE, FIGURE_SIZE);
  placeFigure(gameInfo.field, game);
  gameInfo.pause = game->pause;
  gameInfo.score = game->score;
  gameInfo.high_score = game->high_score;
  gameInfo.level = game->level;
  gameInfo.speed = game->speed;

  return gameInfo;
}

/**
 * @brief Инициализирует или возвращает текущее состояние игры
 * @return Указатель на расширенную структуру состояния игры
 */
ExtendedGameInfo_t* gameStateExt() {
  static ExtendedGameInfo_t game;
  static bool initialized = false;

  if (initialized && !game.field) {
    initialized = false;
  }

  if (!initialized) {
    memset(&game, 0, sizeof(game));

    game.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);
    game.next = createMatrix(FIGURE_SIZE, FIGURE_SIZE);
    game.currentFigure = createMatrix(FIGURE_SIZE, FIGURE_SIZE);

    if (!game.field || !game.next || !game.currentFigure) {
      cleanupGame(&game);
      return NULL;
    }

    game.state = StartSt;
    game.userAction = Up;
    generateFig(&game);
    game.xPos = FIELD_WIDTH / 2;
    game.yPos = 0;
    game.score = 0;
    game.high_score = readHighScore();
    levelUp(&game);
    game.pause = 0;
    game.timer = getCurrentTime();

    initialized = true;
  }
  return &game;
}

/**
 * @brief Обрабатывает пользовательский ввод
 * @param action Действие пользователя
 * @param hold Флаг удержания клавиши
 */
void userInput(UserAction_t action, bool hold) {
  ExtendedGameInfo_t* game = gameStateExt();
  if (!game) return;
  game->userAction = action;
  switch (game->state) {
    case StartSt:
      initGame(game);
      break;
    case Spawn:
      spawnNewFigure(game);
      break;
    case Shifting:
      shiftingFigure(game);
      break;
    case Moving:
      movingFigure(game);
      break;
    case Attaching:
      lockFigure(game);
      break;
    case PauseSt:
      pauseState(game);
      break;
    case GameOver:
      gameOver(game);
      break;
    case ExitSt:
      break;
    default:
      break;
  }
  (void)hold;
}

/**
 * @brief Инициализирует новую игру
 * @param game Указатель на структуру состояния игры
 */
void initGame(ExtendedGameInfo_t* game) {
  switch (game->userAction) {
    case Start:
      for (int i = 0; i < FIELD_HEIGHT; i++) {
        for (int j = 0; j < FIELD_WIDTH; j++) {
          game->field[i][j] = 0;
        }
      }
      game->state = Spawn;
      break;
    case Terminate:
      game->state = ExitSt;
      cleanupGame(game);
      break;
    default:
      game->state = StartSt;
      break;
  }
}

/**
 * @brief Обрабатывает состояние завершения игры
 * @param game Указатель на структуру состояния игры
 */
void gameOver(ExtendedGameInfo_t* game) {
  if (game->score > game->high_score) {
    game->high_score = game->score;
    writeHighScore(game->high_score);
  }

  switch (game->userAction) {
    case Start:
      initGame(game);
      game->score = 0;
      game->pause = 0;
      game->level = 1;
      game->state = Spawn;
      break;
    case Terminate:
      cleanupGame(game);
      game->pause = 0;
      game->state = ExitSt;
      break;
    default:
      game->pause = 2;
      game->state = GameOver;
      break;
  }
}

/**
 * @brief Обрабатывает состояние паузы
 * @param game Указатель на структуру состояния игры
 */
void pauseState(ExtendedGameInfo_t* game) {
  if (game->pause != 0 && game->pause != 1 && game->pause != 2) {
    game->pause = 0;
  }
  switch (game->userAction) {
    case Pause:
      game->state = Moving;
      game->pause = 0;
      break;
    case Terminate:
      game->state = ExitSt;
      game->pause = 2;
      break;
    default:
      game->pause = 1;
      game->state = PauseSt;
      break;
  }
}

/**
 * @brief Обрабатывает движение фигуры вниз
 * @param game Указатель на структуру состояния игры
 */
void shiftingFigure(ExtendedGameInfo_t* game) {
  game->yPos++;
  if (reachedBottom(game)) {
    game->state = Attaching;
    game->yPos--;
    return;
  }
  game->state = Moving;
}

/**
 * @brief Проверяет достижение фигурой нижней границы
 * @param game Указатель на структуру состояния игры
 * @return true если фигура достигла дна, иначе false
 */
bool reachedBottom(ExtendedGameInfo_t* game) {
  for (int i = 0; i < FIGURE_SIZE; i++) {
    for (int j = 0; j < FIGURE_SIZE; j++) {
      int y = game->yPos + i;
      int x = game->xPos + j;
      if (game->currentFigure[i][j]) {
        if (y >= FIELD_HEIGHT) {
          return true;
        } else if (x < 0 || x >= FIELD_WIDTH) {
          return true;
        } else if (y >= 0 && game->field[y][x]) {
          return true;
        }
      }
    }
  }
  return false;
}

/**
 * @brief Читает рекордный счет из файла
 * @return Рекордный счет
 */
int readHighScore() {
  FILE* file = fopen("highscore.txt", "r");
  if (!file) return 0;

  int score = 0;
  fscanf(file, "%d", &score);
  fclose(file);
  return score;
}

/**
 * @brief Записывает рекордный счет в файл
 * @param highScore Рекордный счет для записи
 */
void writeHighScore(int highScore) {
  FILE* file = fopen("highscore.txt", "w");
  if (!file) return;

  fprintf(file, "%d", highScore);
  fclose(file);
}

/**
 * @brief Освобождает ресурсы игры
 * @param game Указатель на структуру состояния игры
 */
void cleanupGame(ExtendedGameInfo_t* game) {
  if (!game) return;

  if (game->field != NULL) freeMatrix(game->field, FIELD_HEIGHT);
  if (game->next != NULL) freeMatrix(game->next, FIGURE_SIZE);
  if (game->currentFigure != NULL) freeMatrix(game->currentFigure, FIGURE_SIZE);
  game->field = NULL;
  game->next = NULL;
  game->currentFigure = NULL;
}

/**
 * @brief Создает новую фигуру
 * @param game Указатель на структуру состояния игры
 */
void spawnNewFigure(ExtendedGameInfo_t* game) {
  for (int i = 0; i < FIGURE_SIZE; i++) {
    for (int j = 0; j < FIGURE_SIZE; j++) {
      game->currentFigure[i][j] = game->next[i][j];
    }
  }
  game->xPos = FIELD_WIDTH / 2 - FIGURE_SIZE / 2;
  game->yPos = -2;
  generateFig(game);
  game->state = Shifting;
  game->timer = getCurrentTime();
}

/**
 * @brief Размещает фигуру на игровом поле
 * @param field Указатель на игровое поле
 * @param game Указатель на структуру состояния игры
 */
void placeFigure(int** field, ExtendedGameInfo_t* game) {
  for (int i = 0; i < FIGURE_SIZE; i++) {
    for (int j = 0; j < FIGURE_SIZE; j++) {
      int y = game->yPos + i;
      int x = game->xPos + j;
      if (y >= 0 && y < FIELD_HEIGHT && x >= 0 && x < FIELD_WIDTH) {
        if (game->currentFigure[i][j]) {
          field[y][x] = game->currentFigure[i][j];
        }
      }
    }
  }
}

/**
 * @brief Генерирует новую фигуру
 * @param game Указатель на структуру состояния игры
 */
void generateFig(ExtendedGameInfo_t* game) {
  for (int i = 0; i < FIGURE_SIZE; i++) {
    for (int j = 0; j < FIGURE_SIZE; j++) {
      game->next[i][j] = 0;
    }
  }
  int shapeType = rand() % 7;
  figureType(game->next, shapeType);
}

/**
 * @brief Определяет тип фигуры
 * @param next Матрица для хранения фигуры
 * @param num Тип фигуры (0-6)
 */
void figureType(int** next, int num) {
  switch (num) {
    case 0:  // O
      for (int i = 1; i <= 2; i++) next[1][i] = 1;
      for (int j = 1; j <= 2; j++) next[2][j] = 1;
      break;
    case 1:  // I
      for (int i = 0; i <= 3; i++) next[2][i] = 2;
      break;
    case 2:  // T
      next[1][2] = 3;
      for (int i = 1; i <= 3; i++) next[2][i] = 3;
      break;
    case 3:  // Z
      for (int i = 1; i <= 2; i++) next[i][1] = 4;
      for (int j = 2; j <= 3; j++) next[j][2] = 4;
      break;
    case 4:  // S
      for (int i = 1; i <= 2; i++) next[2][i] = 5;
      for (int j = 2; j <= 3; j++) next[3][j] = 5;
      break;
    case 5:  // L
      next[1][1] = 6;
      for (int i = 1; i <= 3; i++) next[2][i] = 6;
      break;
    case 6:  // J
      next[1][3] = 7;
      for (int i = 1; i <= 3; i++) next[2][i] = 7;
      break;
  }
}

/**
 * @brief Обрабатывает движение фигуры
 * @param game Указатель на структуру состояния игры
 */
void movingFigure(ExtendedGameInfo_t* game) {
  switch (game->userAction) {
    case Up:
      break;
    case Down:
      game->state = Shifting;
      break;
    case Left:
      if (canMoveLeft(game)) {
        game->xPos--;
      } else
        game->xPos++;
      break;
    case Right:
      if (canMoveRight(game)) {
        game->xPos++;
      } else
        game->xPos--;
      break;
    case Action:
      rotateFigure(game);
      break;
    case Pause:
      game->state = PauseSt;
      game->pause = 1;
      break;
    default:
      break;
  }

  if ((getCurrentTime() - game->timer) >= game->speed) {
    game->timer = getCurrentTime();
    game->state = Shifting;
  }
}

/**
 * @brief Проверяет возможность движения влево
 * @param game Указатель на структуру состояния игры
 * @return true если движение возможно, иначе false
 */
bool canMoveLeft(ExtendedGameInfo_t* game) {
  for (int i = 0; i < FIGURE_SIZE; i++) {
    for (int j = 0; j < FIGURE_SIZE; j++) {
      if (game->currentFigure[i][j]) {
        int x = game->xPos + j - 1;
        if (x < 0 || (game->yPos + i >= 0 && game->field[game->yPos + i][x])) {
          return false;
        }
      }
    }
  }
  return true;
}

/**
 * @brief Проверяет возможность движения вправо
 * @param game Указатель на структуру состояния игры
 * @return true если движение возможно, иначе false
 */
bool canMoveRight(ExtendedGameInfo_t* game) {
  for (int i = 0; i < FIGURE_SIZE; i++) {
    for (int j = 0; j < FIGURE_SIZE; j++) {
      if (game->currentFigure[i][j]) {
        int x = game->xPos + j + 1;
        if (x >= FIELD_WIDTH ||
            (game->yPos + i >= 0 && game->field[game->yPos + i][x])) {
          return false;
        }
      }
    }
  }
  return true;
}

/**
 * @brief Проверяет возможность поворота фигуры
 * @param game Указатель на структуру состояния игры
 * @return true если поворот возможен, иначе false
 */
bool canRotate(ExtendedGameInfo_t* game) {
  int** tempFigure = createMatrix(FIGURE_SIZE, FIGURE_SIZE);
  if (tempFigure) {
    copyMatrix(tempFigure, game->currentFigure, FIGURE_SIZE, FIGURE_SIZE);
    rotateClockwise(tempFigure);
    for (int y = 0; y < FIGURE_SIZE; y++) {
      for (int x = 0; x < FIGURE_SIZE; x++) {
        if (tempFigure[y][x]) {
          int newX = game->xPos + x;
          int newY = game->yPos + y;

          if (newX < 0 || newX >= FIELD_WIDTH || newY >= FIELD_HEIGHT) {
            freeMatrix(tempFigure, FIGURE_SIZE);
            return false;
          }
          if (newY >= 0 && game->field[newY][newX]) {
            freeMatrix(tempFigure, FIGURE_SIZE);
            return false;
          }
        }
      }
    }
  }
  freeMatrix(tempFigure, FIGURE_SIZE);
  return true;
}

/**
 * @brief Поворачивает фигуру
 * @param game Указатель на структуру состояния игры
 */
void rotateFigure(ExtendedGameInfo_t* game) {
  if (canRotate(game)) {
    rotateClockwise(game->currentFigure);
    game->rotation = (game->rotation + 1) % 4;
  }
  if (reachedBottom(game)) {
    rotateClockwise(game->currentFigure);
  }
}

/**
 * @brief Поворачивает матрицу фигуры по часовой стрелке
 * @param figure Матрица фигуры для поворота
 */
void rotateClockwise(int** figure) {
  int temp[FIGURE_SIZE][FIGURE_SIZE] = {0};
  for (int y = 0; y < FIGURE_SIZE; y++) {
    for (int x = 0; x < FIGURE_SIZE; x++) {
      temp[x][FIGURE_SIZE - 1 - y] = figure[y][x];
    }
  }
  for (int y = 0; y < 4; y++) {
    for (int x = 0; x < 4; x++) {
      figure[y][x] = temp[y][x];
    }
  }
}

/**
 * @brief Фиксирует фигуру на поле
 * @param game Указатель на структуру состояния игры
 */
void lockFigure(ExtendedGameInfo_t* game) {
  if (!game || !game->field || !game->currentFigure) return;
  if (!reachedBottom(game)) {
    placeFigure(game->field, game);
    checkLines(game);
    game->state = Spawn;
  } else {
    game->state = GameOver;
    game->pause = 2;
  }
}

/**
 * @brief Проверяет заполненные линии
 * @param game Указатель на структуру состояния игры
 */
void checkLines(ExtendedGameInfo_t* game) {
  int linesCleared = 0;

  for (int y = FIELD_HEIGHT - 1; y >= 0; y--) {
    int lineFull = 1;
    for (int x = 0; x < FIELD_WIDTH; x++) {
      if (!game->field[y][x]) {
        lineFull = 0;
        break;
      }
    }

    if (lineFull) {
      for (int shift = y; shift > 0; shift--) {
        memcpy(game->field[shift], game->field[shift - 1],
               FIELD_WIDTH * sizeof(int));
      }
      memset(game->field[0], 0, FIELD_WIDTH * sizeof(int));
      linesCleared++;
      y++;
    }
  }
  if (linesCleared > 0) {
    countScore(linesCleared, game);
    if (game->score > game->high_score) {
      game->high_score = game->score;
      writeHighScore(game->high_score);
    }
  }
}

/**
 * @brief Подсчитывает очки за очищенные линии
 * @param linesCleared Количество очищенных линий
 * @param game Указатель на структуру состояния игры
 */
void countScore(int linesCleared, ExtendedGameInfo_t* game) {
  switch (linesCleared) {
    case 1:
      game->score += 100;
      break;
    case 2:
      game->score += 300;
      break;
    case 3:
      game->score += 700;
      break;
    case 4:
      game->score += 1500;
      break;
    default:
      break;
  }
  levelUp(game);
}

/**
 * @brief Обновляет уровень игры
 * @param game Указатель на структуру состояния игры
 */
void levelUp(ExtendedGameInfo_t* game) {
  game->level = (game->score / 600) + 1;
  if (game->level > 10) game->level = 10;
  int new_speed = 900 - (game->level * 100);
  game->speed = (new_speed < 100) ? 100 : new_speed;
}

/**
 * @brief Получает текущее время в миллисекундах
 * @return Текущее время в миллисекундах
 */
long long getCurrentTime() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (long long)(tv.tv_sec) * 1000 + (tv.tv_usec / 1000);
}

/**
 * @brief Создает матрицу заданного размера
 * @param rows Количество строк
 * @param cols Количество столбцов
 * @return Указатель на созданную матрицу
 */
int** createMatrix(int rows, int cols) {
  int** matrix = malloc(rows * sizeof(int*));
  if (!matrix) return NULL;

  for (int i = 0; i < rows; i++) {
    matrix[i] = calloc(cols, sizeof(int));
    if (!matrix[i]) {
      for (int j = 0; j < i; j++) free(matrix[j]);
      free(matrix);
      return NULL;
    }
  }
  return matrix;
}

/**
 * @brief Копирует матрицу
 * @param dest Целевая матрица
 * @param src Исходная матрица
 * @param rows Количество строк
 * @param cols Количество столбцов
 */
void copyMatrix(int** dest, int** src, int rows, int cols) {
  if (!dest || !src) return;

  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < cols; j++) {
      dest[i][j] = src[i][j];
    }
  }
}

/**
 * @brief Освобождает память матрицы
 * @param matrix Указатель на матрицу
 * @param rows Количество строк
 */
void freeMatrix(int** matrix, int rows) {
  if (matrix == NULL) {
    return;
  }
  for (int i = 0; i < rows; i++) {
    if (matrix[i] != NULL) {
      free(matrix[i]);
      matrix[i] = NULL;
    }
  }
  free(matrix);
}

/**
 * @brief Освобождает ресурсы структуры GameInfo_t
 * @param gameInfo Указатель на структуру игровой информации
 */
void freeGameInfo(GameInfo_t* gameInfo) {
  if (!gameInfo) return;
  if (gameInfo->field) {
    for (int i = 0; i < FIELD_HEIGHT; i++) {
      free(gameInfo->field[i]);
      gameInfo->field[i] = NULL;
    }
    free(gameInfo->field);
    gameInfo->field = NULL;

    if (gameInfo->next) {
      for (int i = 0; i < FIGURE_SIZE; i++) {
        free(gameInfo->next[i]);
        gameInfo->next[i] = NULL;
      }
      free(gameInfo->next);
      gameInfo->next = NULL;
    }
  }
}
