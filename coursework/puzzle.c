#include "sudoku.h"

int UNSOLVED = 81;

int** createPuzzle() {
    int** puzzle = malloc(9 * sizeof(int*));
    int array[9][9] = {
        { 0, 1, 9, 0, 0, 2, 0, 0, 0 },
        { 4, 7, 0, 6, 9, 0, 0, 0, 1 },
        { 0, 0, 0, 4, 0, 0, 0, 9, 0 },
        { 8, 9, 4, 5, 0, 7, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 2, 0, 1, 9, 5, 8 },
        { 0, 5, 0, 0, 0, 6, 0, 0, 0 },
        { 6, 0, 0, 0, 2, 8, 0, 7, 9 },
        { 0, 0, 0, 1, 0, 0, 8, 6, 0 }
    };

    for (int i = 0; i < 9; i++) {
        puzzle[i] = malloc(9 * sizeof(int));
        memcpy(puzzle[i], array[i], 9 * sizeof(int));
    }
    return puzzle;
}

Sudoku* setUpPuzzle(int** puzzle) {
    Sudoku* game = malloc(sizeof(Sudoku));
    game->grid = malloc(9 * sizeof(Square**));

    Box* head_box = NULL;
    Box* tail_box = NULL;
    Box* box_map[9];
    //создание 9 блоков
    for (int b = 0; b < 9; b++) {
        Box* new_box = malloc(sizeof(Box));
        new_box->used_mask = 0;
        new_box->next = NULL;
        //обновление указателей
        for (int k = 0; k < 9; k++) {
            new_box->squares[k] = NULL;
        }
        if (!head_box) head_box = new_box;
        else tail_box->next = new_box;
        tail_box = new_box;
        box_map[b] = new_box;
    }
    game->boxes_head = head_box;
    //создание сетки
    for (int i = 0; i < 9; i++) {
        game->grid[i] = malloc(9 * sizeof(Square*));

        int box_row = (i / 3) * 3;                                      // вынос вычислений из цикла
        int local_row = (i % 3) * 3;
        for (int j = 0; j < 9; j++) {
            Square* sq = malloc(sizeof(Square));
            sq->data.raw = 0;
            sq->row = i;
            sq->col = j;
            //индекс блока
            int box_idx = box_row + (j / 3);
            sq->box = box_map[box_idx];

            int local_idx = local_row + (j % 3);
            sq->box->squares[local_idx] = sq;

            if (puzzle[i][j] != 0) {
                sq->data.bits.value = puzzle[i][j];
                sq->data.bits.state = CELL_FIXED;
                sq->data.bits.possible = 0;
                UNSOLVED--;
                sq->box->used_mask |= (1 << (puzzle[i][j] - 1));
            }
            else {
                sq->data.bits.value = 0;
                sq->data.bits.state = CELL_EMPTY;
                sq->data.bits.possible = 0x1FF;//ставим один
            }
            game->grid[i][j] = sq;
        }
    }
    return game;
}
void free_sudoku(Sudoku* game) {
    Box* current = game->boxes_head;
    while (current) {
        Box* temp = current;
        current = current->next;
        free(temp);
    }
    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
            free(game->grid[i][j]);
        }
        free(game->grid[i]);
    }
    free(game->grid);
    free(game);
}