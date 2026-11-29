
#ifndef SOLVER_H
#define SOLVER_H

#include "sudoku.h"

int is_valid(Square*** grid, int row, int col, int digit);
int find_best_empty(Square*** grid, int* r, int* c);
int solve_sudoku(Sudoku* game);
int get_recursion_steps(void);
void reset_recursion_steps(void);
long long get_is_valid_calls(void);
void reset_is_valid_calls(void);

#endif