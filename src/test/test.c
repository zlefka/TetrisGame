#include "test.h"

START_TEST(test_init_gameInfo) {
  GameInfo_t gameInfo = updateCurrentState();
  ck_assert_ptr_nonnull(gameInfo.field);
  ck_assert_ptr_nonnull(gameInfo.next);
  ck_assert_int_eq(gameInfo.score, 0);
  ck_assert_int_eq(gameInfo.high_score, readHighScore());
  ck_assert_int_eq(gameInfo.high_score, 0);
  ck_assert_int_eq(gameInfo.level, 1);
  ck_assert_int_eq(gameInfo.pause, 0);
  ck_assert_int_eq(gameInfo.speed, 800);
  freeGameInfo(&gameInfo);
}
END_TEST

START_TEST(test2_score) {
  ExtendedGameInfo_t *game = gameStateExt();
  writeHighScore(1000);
  ck_assert_int_eq(readHighScore(), 1000);
  writeHighScore(0);
  ck_assert_int_eq(readHighScore(), 0);
  cleanupGame(game);
}
END_TEST

START_TEST(test3_userInput) {
  ExtendedGameInfo_t *game = gameStateExt();
  userInput(Start, false);
  ck_assert_int_eq(game->state, Spawn);
  cleanupGame(game);
}
END_TEST

START_TEST(test4_userInput) {
  ExtendedGameInfo_t *game = gameStateExt();
  userInput(Terminate, false);
  ck_assert_int_eq(game->state, ExitSt);
  cleanupGame(game);
}
END_TEST

START_TEST(test5_userInput) {
  ExtendedGameInfo_t *game = gameStateExt();
  spawnNewFigure(game);
  ck_assert_int_eq(game->state, Shifting);
  cleanupGame(game);
}
END_TEST

START_TEST(test6_userInput) {
  ExtendedGameInfo_t *game = gameStateExt();
  shiftingFigure(game);
  ck_assert_int_eq(game->state, Moving);
  cleanupGame(game);
}
END_TEST

START_TEST(test7_userInput) {
  ExtendedGameInfo_t game = {0};
  game.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);
  game.currentFigure = createMatrix(FIGURE_SIZE, FIGURE_SIZE);

  // Фигура у самого дна
  game.yPos = FIELD_HEIGHT - 1;
  game.currentFigure[0][0] = 1;  // Один блок в верхнем углу фигуры

  shiftingFigure(&game);
  ck_assert_int_eq(game.state, Attaching);
  ck_assert_int_eq(game.yPos, FIELD_HEIGHT - 1);  // Позиция не изменилась

  freeMatrix(game.field, FIELD_HEIGHT);
  freeMatrix(game.currentFigure, FIGURE_SIZE);
}
END_TEST

START_TEST(test8_userInput) {
  ExtendedGameInfo_t *game = gameStateExt();
  userInput(Start, false);
  ck_assert_int_eq(game->state, Spawn);

  game->state = Moving;
  userInput(Down, false);
  ck_assert_int_eq(game->state, Shifting);

  cleanupGame(game);
}
END_TEST

START_TEST(test9_userInput) {
  // Создаём локальную копию структуры
  ExtendedGameInfo_t game;
  memset(&game, 0, sizeof(game));

  // Инициализация матриц с проверкой
  game.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);
  game.currentFigure = createMatrix(FIGURE_SIZE, FIGURE_SIZE);
  ck_assert_ptr_nonnull(game.field);
  ck_assert_ptr_nonnull(game.currentFigure);

  // Настройка тестового сценария
  game.currentFigure[FIGURE_SIZE - 1][0] = 1;  // Нижний блок
  game.state = Moving;
  game.yPos = FIELD_HEIGHT - 1;  // Фигура выходит за дно
  game.xPos = 0;

  // Вызов тестируемой функции
  lockFigure(&game);
  ck_assert_int_eq(game.state, GameOver);

  // Очистка только локальных ресурсов
  if (game.field) {
    freeMatrix(game.field, FIELD_HEIGHT);
    game.field = NULL;
  }
  if (game.currentFigure) {
    freeMatrix(game.currentFigure, FIGURE_SIZE);
    game.currentFigure = NULL;
  }
}
END_TEST

// Тесты для gameStateExt()
START_TEST(test10_gameStateExt_initialization) {
  ExtendedGameInfo_t *game = gameStateExt();
  ck_assert_ptr_nonnull(game);
  ck_assert_int_eq(game->state, StartSt);
  ck_assert_int_eq(game->score, 0);
}
END_TEST

// Тесты для reachedBottom()
START_TEST(test11_reachedBottom_valid) {
  ExtendedGameInfo_t game = {0};
  game.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);
  game.currentFigure = createMatrix(FIGURE_SIZE, FIGURE_SIZE);

  // Активируем нижний правый угол фигуры
  game.currentFigure[FIGURE_SIZE - 1][FIGURE_SIZE - 1] = 1;

  // Тест 1: Фигура не у дна (верх фигуры у y=16 при FIELD_HEIGHT=20)
  game.yPos = FIELD_HEIGHT - FIGURE_SIZE - 1;
  ck_assert(!reachedBottom(&game));

  // Тест 2: Фигура у дна (нижний блок на y=19)
  game.yPos = FIELD_HEIGHT - 1;
  ck_assert(reachedBottom(&game));

  // Тест 3: Фигура частично за дном (должно возвращать true)
  game.yPos = FIELD_HEIGHT;
  ck_assert(reachedBottom(&game));

  freeMatrix(game.field, FIELD_HEIGHT);
  freeMatrix(game.currentFigure, FIGURE_SIZE);
}
END_TEST

START_TEST(test12_levelUp) {
  ExtendedGameInfo_t game = {0};
  game.score = 600;
  levelUp(&game);
  ck_assert_int_eq(game.level, 2);
  ck_assert_int_eq(game.speed, 700);  // 900 - 2*100
}
END_TEST

START_TEST(test13_rotate_at_borders) {
  ExtendedGameInfo_t game = {0};
  game.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);
  game.currentFigure = createMatrix(FIGURE_SIZE, FIGURE_SIZE);

  // Фигура у правой границы
  game.xPos = FIELD_WIDTH - 1;
  game.yPos = 5;
  game.currentFigure[0][0] = 1;

  ck_assert(!canRotate(&game));  // Не должно позволить вращение

  freeMatrix(game.field, FIELD_HEIGHT);
  freeMatrix(game.currentFigure, FIGURE_SIZE);
}
END_TEST

START_TEST(test14_canMoveLeft) {
  ExtendedGameInfo_t game = {0};
  game.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);
  game.currentFigure = createMatrix(FIGURE_SIZE, FIGURE_SIZE);

  // Фигура у левого края
  game.xPos = 0;
  game.currentFigure[0][0] = 1;
  ck_assert(!canMoveLeft(&game));

  // Фигура может двигаться влево
  game.xPos = 1;
  ck_assert(canMoveLeft(&game));

  // Препятствие слева
  game.field[0][0] = 1;
  ck_assert(!canMoveLeft(&game));

  freeMatrix(game.field, FIELD_HEIGHT);
  freeMatrix(game.currentFigure, FIGURE_SIZE);
}
END_TEST

// Тест для canMoveRight()
START_TEST(test15_canMoveRight) {
  ExtendedGameInfo_t game = {0};
  game.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);
  game.currentFigure = createMatrix(FIGURE_SIZE, FIGURE_SIZE);

  // Фигура у правого края
  game.xPos = FIELD_WIDTH - 1;
  game.currentFigure[0][0] = 1;
  ck_assert(!canMoveRight(&game));

  // Фигура может двигаться вправо
  game.xPos = FIELD_WIDTH - 2;
  ck_assert(canMoveRight(&game));

  // Препятствие справа
  game.field[0][FIELD_WIDTH - 1] = 1;
  ck_assert(!canMoveRight(&game));

  freeMatrix(game.field, FIELD_HEIGHT);
  freeMatrix(game.currentFigure, FIGURE_SIZE);
}
END_TEST

// Тест для countScore()
START_TEST(test16_countScore) {
  ExtendedGameInfo_t game = {0};
  game.score = 0;

  countScore(1, &game);
  ck_assert_int_eq(game.score, 100);

  countScore(2, &game);
  ck_assert_int_eq(game.score, 400);  // 100 + 300

  countScore(4, &game);
  ck_assert_int_eq(game.score, 1900);  // 400 + 1500
}
END_TEST

START_TEST(test17_levelUp1) {
  ExtendedGameInfo_t game = {0};
  game.score = 0;
  levelUp(&game);
  ck_assert_int_eq(game.level, 1);
  ck_assert_int_eq(game.speed, 800);

  game.score = 600;
  levelUp(&game);
  ck_assert_int_eq(game.level, 2);
  ck_assert_int_eq(game.speed, 700);

  game.score = 6000;
  levelUp(&game);
  ck_assert_int_eq(game.level, 10);   // Максимальный уровень
  ck_assert_int_eq(game.speed, 100);  // Минимальная скорость
}
END_TEST

START_TEST(test18_pause_toggle) {
  ExtendedGameInfo_t *game = gameStateExt();

  // Имитируем начало игры
  game->state = Moving;
  game->pause = 0;

  // Включаем паузу
  userInput(Pause, false);
  ck_assert_int_eq(game->state, PauseSt);
  ck_assert_int_eq(game->pause, 1);

  // Выключаем паузу
  userInput(Pause, false);
  ck_assert_int_eq(game->state, Moving);
  ck_assert_int_eq(game->pause, 0);

  cleanupGame(game);
}
END_TEST

START_TEST(test19_pause_drawing) {
  ExtendedGameInfo_t *game = gameStateExt();
  GameInfo_t gameInfo;

  // Включаем паузу
  game->state = Moving;
  userInput(Pause, false);

  // Проверяем флаг паузы в GameInfo_t
  gameInfo = updateCurrentState();
  ck_assert_int_eq(gameInfo.pause, 1);

  freeGameInfo(&gameInfo);
  cleanupGame(game);
}
END_TEST

START_TEST(test20_pause_from_different_states) {
  ExtendedGameInfo_t *game = gameStateExt();

  // 1. Из Moving
  game->state = Moving;
  userInput(Pause, false);
  ck_assert_int_eq(game->state, PauseSt);
  userInput(Pause, false);
  ck_assert_int_eq(game->state, Moving);

  // 2. Из Spawn
  game->state = Spawn;
  userInput(Pause, false);
  ck_assert_int_eq(game->state, Shifting);  // Пауза переводит в Moving

  // 3. Из GameOver
  game->state = GameOver;
  userInput(Pause, false);
  ck_assert_int_eq(game->state, GameOver);  // Не изменяется

  cleanupGame(game);
}
END_TEST

START_TEST(test21_pause_terminate) {
  ExtendedGameInfo_t *game = gameStateExt();

  // Включаем паузу
  game->state = Moving;
  userInput(Pause, false);

  // Выходим через Terminate
  userInput(Terminate, false);
  ck_assert_int_eq(game->state, ExitSt);
  ck_assert_int_eq(game->pause, 2);

  cleanupGame(game);
}
END_TEST

START_TEST(test23_checkLines_partial_lines) {
  ExtendedGameInfo_t game;
  memset(&game, 0, sizeof(game));
  game.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);

  // Создаем частично заполненные линии
  for (int y = FIELD_HEIGHT - 3; y < FIELD_HEIGHT; y++) {
    for (int x = 0; x < FIELD_WIDTH - 1;
         x++) {  // Не заполняем последний столбец
      game.field[y][x] = 1;
    }
  }

  game.score = 0;
  checkLines(&game);

  // Проверяем что:
  // 1. Ни одна линия не очищена
  for (int y = FIELD_HEIGHT - 3; y < FIELD_HEIGHT; y++) {
    ck_assert_int_eq(game.field[y][FIELD_WIDTH - 2], 1);
  }

  // 2. Счет не изменился
  ck_assert_int_eq(game.score, 0);

  freeMatrix(game.field, FIELD_HEIGHT);
}
END_TEST

START_TEST(test24_checkLines_high_score) {
  ExtendedGameInfo_t game;
  memset(&game, 0, sizeof(game));
  game.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);

  // Устанавливаем текущий рекорд
  game.high_score = 500;

  // Создаем 4 полные линии (1500 очков)
  for (int y = FIELD_HEIGHT - 4; y < FIELD_HEIGHT; y++) {
    for (int x = 0; x < FIELD_WIDTH; x++) {
      game.field[y][x] = 1;
    }
  }

  checkLines(&game);

  // Проверяем что рекорд обновился
  ck_assert_int_eq(game.high_score, 1500);

  freeMatrix(game.field, FIELD_HEIGHT);
}
END_TEST

START_TEST(test25_movingFigure_down) {
  ExtendedGameInfo_t game;
  memset(&game, 0, sizeof(game));
  game.state = Moving;
  game.userAction = Down;
  game.timer = getCurrentTime();
  game.speed =
      1000;  // Большое значение, чтобы автоматический сдвиг не сработал

  movingFigure(&game);

  ck_assert_int_eq(game.state, Shifting);
}
END_TEST

START_TEST(test26_movingFigure_left) {
  ExtendedGameInfo_t game;
  memset(&game, 0, sizeof(game));
  game.state = Moving;
  game.userAction = Left;
  game.xPos = 5;  // Стартовая позиция
  game.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);
  game.currentFigure = createMatrix(FIGURE_SIZE, FIGURE_SIZE);
  game.currentFigure[0][0] = 1;  // Простая фигура

  // Первый случай - движение возможно
  movingFigure(&game);
  ck_assert_int_eq(game.xPos, 4);

  // Второй случай - движение невозможно (у стены)
  game.xPos = 0;
  movingFigure(&game);
  ck_assert_int_eq(game.xPos, 1);  // Должно оттолкнуться

  freeMatrix(game.field, FIELD_HEIGHT);
  freeMatrix(game.currentFigure, FIGURE_SIZE);
}
END_TEST

START_TEST(test27_movingFigure_right) {
  ExtendedGameInfo_t game;
  memset(&game, 0, sizeof(game));
  game.state = Moving;
  game.userAction = Right;
  game.xPos = 5;
  game.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);
  game.currentFigure = createMatrix(FIGURE_SIZE, FIGURE_SIZE);
  game.currentFigure[0][0] = 1;

  // Движение возможно
  movingFigure(&game);
  ck_assert_int_eq(game.xPos, 6);

  // Движение невозможно (у стены)
  game.xPos = FIELD_WIDTH - 1;
  movingFigure(&game);
  ck_assert_int_eq(game.xPos, FIELD_WIDTH - 2);

  freeMatrix(game.field, FIELD_HEIGHT);
  freeMatrix(game.currentFigure, FIGURE_SIZE);
}
END_TEST

START_TEST(test28_movingFigure_rotate) {
  ExtendedGameInfo_t game;
  memset(&game, 0, sizeof(game));
  game.state = Moving;
  game.userAction = Action;
  game.field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);
  game.currentFigure = createMatrix(FIGURE_SIZE, FIGURE_SIZE);

  // Фигура, которую можно повернуть
  game.currentFigure[0][1] = 1;
  game.currentFigure[1][1] = 1;
  game.currentFigure[2][1] = 1;
  game.xPos = 5;
  game.yPos = 5;

  movingFigure(&game);

  // Проверяем, что фигура повернута
  ck_assert_int_eq(game.currentFigure[1][0], 0);
  ck_assert_int_eq(game.currentFigure[1][2], 1);

  freeMatrix(game.field, FIELD_HEIGHT);
  freeMatrix(game.currentFigure, FIGURE_SIZE);
}
END_TEST

START_TEST(test29_movingFigure_auto_shift) {
  ExtendedGameInfo_t game;
  memset(&game, 0, sizeof(game));
  game.state = Moving;
  game.userAction = Up;  // Любое действие, не вызывающее сдвиг
  game.timer =
      getCurrentTime() - 1000;  // Прошло больше времени, чем game.speed
  game.speed = 500;

  movingFigure(&game);

  ck_assert_int_eq(game.state, Shifting);
}
END_TEST

START_TEST(test30_userInput_shifting) {
  // 1. Инициализация с очисткой предыдущего состояния
  ExtendedGameInfo_t *game = gameStateExt();
  ck_assert_ptr_nonnull(game);
  cleanupGame(game);  // Очищаем предыдущее состояние

  // 2. Инициализируем только необходимые поля
  game->field = createMatrix(FIELD_HEIGHT, FIELD_WIDTH);
  game->next = createMatrix(FIGURE_SIZE, FIGURE_SIZE);
  game->currentFigure = createMatrix(FIGURE_SIZE, FIGURE_SIZE);
  ck_assert_ptr_nonnull(game->field);
  ck_assert_ptr_nonnull(game->next);
  ck_assert_ptr_nonnull(game->currentFigure);

  // 3. Тест обычного сдвига
  game->state = Shifting;
  game->yPos = 5;
  game->xPos = 3;

  // Устанавливаем простую фигуру (вертикальная палка)
  for (int i = 0; i < FIGURE_SIZE; i++) {
    game->currentFigure[i][0] = 1;
  }

  userInput(Down, false);
  ck_assert_int_eq(game->state, Moving);
  ck_assert_int_eq(game->yPos, 6);

  // 4. Тест достижения дна
  game->state = Shifting;
  game->yPos = FIELD_HEIGHT - 1;

  userInput(Down, false);
  ck_assert_int_eq(game->state, Attaching);
  ck_assert_int_eq(game->yPos, FIELD_HEIGHT - 1);

  // 5. Тест коллизии с установленными блоками
  game->state = Shifting;
  game->yPos = FIELD_HEIGHT - 2;

  // Создаем "пол" из блоков
  for (int x = 0; x < FIELD_WIDTH; x++) {
    game->field[FIELD_HEIGHT - 1][x] = 1;
  }

  userInput(Down, false);
  ck_assert_int_eq(game->state, Attaching);
  ck_assert_int_eq(game->yPos, FIELD_HEIGHT - 2);

  // 6. Полная очистка
  cleanupGame(game);

  // 7. Проверка, что память освобождена
  ck_assert_ptr_null(game->field);
  ck_assert_ptr_null(game->next);
  ck_assert_ptr_null(game->currentFigure);
}
END_TEST

START_TEST(test31_gameOver_restart) {
  ExtendedGameInfo_t *game = gameStateExt();
  ck_assert_ptr_nonnull(game);

  // Настраиваем состояние GameOver
  game->state = GameOver;
  game->score = 1000;
  game->high_score = 500;
  game->userAction = Start;

  gameOver(game);

  // Проверяем рестарт
  ck_assert_int_eq(game->state, Spawn);
  ck_assert_int_eq(game->score, 0);
  ck_assert_int_eq(game->high_score, 1000);  // Рекорд обновился
  ck_assert_int_eq(game->level, 1);
  ck_assert_int_eq(game->speed, DEFAULT_SPEED);

  cleanupGame(game);
}
END_TEST

START_TEST(test32_gameOver_terminate) {
  ExtendedGameInfo_t *game = gameStateExt();
  ck_assert_ptr_nonnull(game);

  // Настраиваем состояние GameOver
  game->state = GameOver;
  game->userAction = Terminate;

  gameOver(game);

  // Проверяем завершение
  ck_assert_int_eq(game->state, ExitSt);
  ck_assert_ptr_null(game->field);  // Память должна быть освобождена

  // Дополнительная проверка для cleanupGame
  ck_assert_ptr_null(game->next);
  ck_assert_ptr_null(game->currentFigure);
}
END_TEST

Suite *tetris_tests() {
  Suite *suite = suite_create("states");
  TCase *t_case = tcase_create("states");

  suite_add_tcase(suite, t_case);
  tcase_add_test(t_case, test_init_gameInfo);
  tcase_add_test(t_case, test2_score);
  tcase_add_test(t_case, test3_userInput);
  tcase_add_test(t_case, test4_userInput);
  tcase_add_test(t_case, test5_userInput);
  tcase_add_test(t_case, test6_userInput);
  tcase_add_test(t_case, test7_userInput);
  tcase_add_test(t_case, test8_userInput);
  tcase_add_test(t_case, test9_userInput);
  tcase_add_test(t_case, test10_gameStateExt_initialization);
  tcase_add_test(t_case, test11_reachedBottom_valid);
  tcase_add_test(t_case, test12_levelUp);
  tcase_add_test(t_case, test13_rotate_at_borders);
  tcase_add_test(t_case, test14_canMoveLeft);
  tcase_add_test(t_case, test15_canMoveRight);
  tcase_add_test(t_case, test16_countScore);
  tcase_add_test(t_case, test17_levelUp1);
  tcase_add_test(t_case, test18_pause_toggle);
  tcase_add_test(t_case, test20_pause_from_different_states);
  tcase_add_test(t_case, test19_pause_drawing);
  tcase_add_test(t_case, test21_pause_terminate);
  tcase_add_test(t_case, test23_checkLines_partial_lines);
  tcase_add_test(t_case, test24_checkLines_high_score);
  tcase_add_test(t_case, test25_movingFigure_down);
  tcase_add_test(t_case, test26_movingFigure_left);
  tcase_add_test(t_case, test27_movingFigure_right);
  tcase_add_test(t_case, test28_movingFigure_rotate);
  tcase_add_test(t_case, test29_movingFigure_auto_shift);
  tcase_add_test(t_case, test30_userInput_shifting);
  tcase_add_test(t_case, test31_gameOver_restart);
  tcase_add_test(t_case, test32_gameOver_terminate);

  return suite;
}