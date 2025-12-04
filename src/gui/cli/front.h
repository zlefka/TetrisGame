#ifndef FRONT_H
#define FRONT_H

#include <locale.h>
#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "../../brick_game/game.h"
#include "../../brick_game/tetris/tetris_backend.h"

#define FIELD_WIDTH 10
#define FIELD_HEIGHT 20
#define FIGURE_SIZE 4
#define ENTER 10

void startPoint();
WINDOW *initNcurses();
void drawField(GameInfo_t *gameInfo, WINDOW *win);
void drawNextField(GameInfo_t *gameInfo, WINDOW *win);
void drawInfoField(GameInfo_t *gameInfo, WINDOW *win);
void cleanupWindows(WINDOW *mainWin, WINDOW *nextFigWin, WINDOW *infoWin);

#endif