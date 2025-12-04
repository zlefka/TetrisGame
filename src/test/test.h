#ifndef S21_MATRIX_TEST_H
#define S21_MATRIX_TEST_H

#include <check.h>
#include <ncurses.h>
#include <stdio.h>

#include "../brick_game/game.h"
#include "../brick_game/tetris/tetris_backend.h"

void run_tests();
void run_testcase(Suite *testcase, int counter_testcase);

Suite *tetris_tests();

#endif