#include <intrin.h>
#include "sudoku.h"

static int recursion_steps = 0;

int get_recursion_steps(void) { return recursion_steps;  }
void reset_recursion_steps(void) { recursion_steps = 0; }

typedef struct {
    int cell[81];
    unsigned short row[9], col[9], box[9];
}State;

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


int search(State* s) {
    recursion_steps++;

    int best = -1, best_cnt = 10;
    unsigned short best_mask = 0;

    int best_r = -1, best_c = -1, best_b = -1;

    for (int i = 0; i < 81; i++) {
        if (s->cell[i]) continue;
        int r = i / 9, c = i % 9;
        unsigned short candidates = ~(s->row[r] | s->col[c] | s->box[(r / 3) * 3 + c / 3]) & 0x1FF;
        int n = (int)__popcnt(candidates);
        if (n < best_cnt) {
            best_cnt = n;
            best = i;
            best_mask = candidates;

            best_r = r;                                                         // повторные вычисления 
            best_c = c; 
            best_b = (r / 3) * 3 + c / 3;

            if (n <= 1) break;
        }
    }
    if (best < 0) return 1;
    if (best_cnt == 0) return 0;

    int r = best_r;
    int c = best_c;
    int b = best_b;
    while (best_mask) {
        unsigned long bit;
        _BitScanForward(&bit, best_mask);
        best_mask &= best_mask - 1;
        unsigned short m = (unsigned short)(1u << bit);

        s->cell[best] = (int)bit + 1;
        s->row[r] |= m;
        s->col[c] |= m;
        s->box[b] |= m;
        if (search(s)) return 1;
        s->row[r] &= ~m;
        s->col[c] &= ~m;
        s->box[b] &= ~m;
        s->cell[best] = 0;
    }
    return 0;
}
int solve_sudoku(Sudoku* game) {                                       
    State s = { 0 };
    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
            int v = game->grid[i][j]->data.bits.value;
            s.cell[i * 9 + j] = v;
            if (v) {
                unsigned short m = (unsigned short)(1u << (v - 1));
                s.row[i] |= m;
                s.col[j] |= m;
                s.box[(i / 3) * 3 + j / 3] |= m;
            }
        }
    }
        if (!search(&s)) return 0;

        for (int k = 0; k < 9; k++) {
            for (int l = 0; l < 9; l++) {
                game->grid[k][l]->data.bits.value = s.cell[k * 9 + l];
            }
        }
        return 1;
}