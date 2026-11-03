
#ifndef SOLVER_H
#define SOLVER_H

#include "sudoku.h"

int is_valid(Square*** grid, int row, int col, int digit);
int find_best_empty(Square*** grid, int* r, int* c);
int solve_sudoku(Sudoku* game);

#endif