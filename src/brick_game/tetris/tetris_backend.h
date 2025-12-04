#ifndef TETRIS_BACKEND_H
#define TETRIS_BACKEND_H

//#include "../../gui/cli/front.h"
#include <locale.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include "../game.h"

#define FIELD_WIDTH 10
#define FIELD_HEIGHT 20
#define FIGURE_SIZE 4
#define DEFAULT_SPEED 800

typedef enum {
  StartSt = 0,
  Spawn,
  Moving,
  Shifting,
  Attaching,
  GameOver,
  PauseSt,
  ExitSt
} gameState_t;

typedef struct {
  int** field;
  int** next;
  int score;
  int high_score;
  int level;
  int speed;
  int pause;
  bool hold;
  long long timer;
  gameState_t state;
  int** currentFigure;
  int typeOfFigure;
  int xPos;
  int yPos;
  int rotation;
  UserAction_t userAction;
} ExtendedGameInfo_t;

ExtendedGameInfo_t* gameStateExt();
void freeGameInfo(GameInfo_t* gameInfo);
void figureType(int** next, int num);
void userInput(UserAction_t action, bool hold);
void initGame(ExtendedGameInfo_t* game);
void gameOver(ExtendedGameInfo_t* game);
void pauseState(ExtendedGameInfo_t* game);
void shiftingFigure(ExtendedGameInfo_t* game);
bool reachedBottom(ExtendedGameInfo_t* game);
void resFigure(ExtendedGameInfo_t* game);
int readHighScore();
void writeHighScore(int highScore);
void cleanupGame(ExtendedGameInfo_t* game);
void spawnNewFigure(ExtendedGameInfo_t* game);
void placeFigure(int** field, ExtendedGameInfo_t* game);
void generateFig(ExtendedGameInfo_t* game);
bool canRotate(ExtendedGameInfo_t* game);
void rotateFigure(ExtendedGameInfo_t* game);
void rotateClockwise(int** figure);
void countScore(int linesCleared, ExtendedGameInfo_t* game);
void levelUp(ExtendedGameInfo_t* game);
void lockFigure(ExtendedGameInfo_t* game);
void checkLines(ExtendedGameInfo_t* game);
void movingFigure(ExtendedGameInfo_t* game);
bool canMoveLeft(ExtendedGameInfo_t* game);
bool canMoveRight(ExtendedGameInfo_t* game);
int** createMatrix(int rows, int cols);
void copyFigMatrix(int** dest, int src[4][4]);
void copyMatrix(int** dest, int** src, int rows, int cols);
// void resetTheMatrix(int** src, int rows, int cols);
void freeMatrix(int** matrix, int rows);
long long getCurrentTime();

#endif