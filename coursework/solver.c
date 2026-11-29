#include "sudoku.h"

static int recursion_steps = 0;
static long long is_valid_calls = 0;
long long get_is_valid_calls(void) { return is_valid_calls; }
void reset_is_valid_calls(void) { is_valid_calls = 0; }
int get_recursion_steps(void) { return recursion_steps;  }
void reset_recursion_steps(void) { recursion_steps = 0; }

void give_hint(Sudoku* game) {
    if (!game || !game->solution_ready) return;

    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
            Square* sq = game->grid[i][j];
            int correct_digit = game->solution[i][j];
            if (sq->data.bits.value == correct_digit) {
                continue;
            }
            if (sq->data.bits.state == CELL_EMPTY ||
                sq->data.bits.state == CELL_USER ||
                sq->data.bits.state == CELL_WRONG) {

                sq->data.bits.value = correct_digit;
                sq->data.bits.state = CELL_SOLVED;
                return;
            }
        }
    }
}
static void copy_solution(Square*** grid, int solution[9][9]) {
    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
            solution[i][j] = grid[i][j]->data.bits.value;
        }
    }
}

int pre_solve(Sudoku* game) {
    if (!game) return 0;

    int temp_solution[9][9];
    CellState temp_states[9][9];

    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
            temp_solution[i][j] = game->grid[i][j]->data.bits.value;
            temp_states[i][j] = game->grid[i][j]->data.bits.state;
        }
    }

    if (solve_sudoku(game)) {
        copy_solution(game->grid, game->solution);
        game->solution_ready = 1;

        for (int i = 0; i < 9; i++) {
            for (int j = 0; j < 9; j++) {
                game->grid[i][j]->data.bits.value = temp_solution[i][j];
                game->grid[i][j]->data.bits.state = temp_states[i][j];
            }
        }
        return 1;
    }

    game->solution_ready = 0;
    return 0;
}

int is_valid(Square*** grid, int row, int col, int digit) {                                     // Оптимизировать: много проверок для каждой клетки через циклы 
    is_valid_calls++;
    for (int j = 0; j < 9; j++)
        if (j != col && grid[row][j]->data.bits.value == digit) return 0;
    for (int i = 0; i < 9; i++)
        if (i != row && grid[i][col]->data.bits.value == digit) return 0;

    int start_r = row - row % 3;
    int start_c = col - col % 3;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (grid[start_r + i][start_c + j]->data.bits.value == digit) return 0;

    return 1;
}

int find_best_empty(Square*** grid, int* r, int* c) {                                   // проход по всему полю на каждом шаге рекурсии 
    int min_possibilities = 10;
    int found = 0;

    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
            if (grid[i][j]->data.bits.value == 0) {
                int count = 0;
                for (int d = 1; d <= 9; d++) {
                    if (is_valid(grid, i, j, d)) count++;
                }

                if (count < min_possibilities) {
                    min_possibilities = count;
                    *r = i;
                    *c = j;
                    found = 1;
                    if (min_possibilities == 1) return 1;
                }
            }
        }
    }
    return found;
}

int solve_sudoku(Sudoku* game) {                                        // пвторная проверка is_valid после нахождения find_best_empty
    recursion_steps++;
    /*if (recursion_steps % 500 == 0) {
        printf("Solving steps: %d\n", recursion_steps);
        fflush(stdout);
    }*/

    int row, col;
    if (!find_best_empty(game->grid, &row, &col)) {
        return 1;
    }

    Square* sq = game->grid[row][col];
    for (int digit = 1; digit <= 9; digit++) {
        if (is_valid(game->grid, row, col, digit)) {
            sq->data.bits.value = digit;
            if (solve_sudoku(game)) {
                return 1;
            }
            sq->data.bits.value = 0;
        }
    }

    return 0;
}