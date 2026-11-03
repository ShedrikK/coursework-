#ifndef SUDOKU_H
#define SUDOKU_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
//для цвета цифры
typedef enum {
    CELL_EMPTY = 0,
    CELL_FIXED = 1,
    CELL_USER = 2,
    CELL_SOLVED = 3,
    CELL_WRONG = 4
} CellState;

typedef union {
    int raw;
    struct {
        unsigned int value : 4;
        unsigned int state : 3;
        unsigned int possible : 9;
        unsigned int reserved : 16;
    } bits;
} CellData;

typedef struct Box Box;
typedef struct Square Square;
//блок 3х3
struct Box {
    Square* squares[9];//массив из 9 указателей на клетки этого блока
    struct Box* next;//указатель на след. блок
    unsigned short used_mask;//битовая маска занята ли цифра
};
//клетка
struct Square {
    CellData data;
    Box* box;
    int row, col;
};

typedef struct Sudoku {
    Square*** grid;//динамический двумерный массив указателей на клетки
    Box* boxes_head;//указатель на первый элемент связного списка блоков 3х3
    int solution[9][9];
    int solution_ready;
} Sudoku;

int** createPuzzle();
Sudoku* setUpPuzzle(int** puzzle);
int solve_sudoku(Sudoku* game);
void free_sudoku(Sudoku* game);

extern int UNSOLVED;
#endif