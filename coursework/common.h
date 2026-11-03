#ifndef COMMON_H
#define COMMON_H

#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>   
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sudoku.h"

//состояние игры
typedef enum {
    STATE_MENU,
    STATE_GAME,
    STATE_RECORDS,
    STATE_ABOUT,
    STATE_HELP,
    STATE_EXIT
} GameState;
void give_hint(Sudoku* game);
void init_opengl(HWND hwnd);
void cleanup_opengl(void);
void render_frame(void);
void handle_input(WPARAM key);
int pre_solve(Sudoku* game);

// Изменённый прототип: теперь передаём difficulty
void save_record(const char* name, int time, const char* difficulty);
void load_records_for(const char* difficulty);
void init_font(HDC hdc);
void destroy_font(void);
void draw_text_gl(float x, float y, const char* text, float r, float g, float b);
Sudoku* start_game(const char* difficulty);

extern HDC hDC;
extern HGLRC hRC;
extern HWND hWnd;
extern GameState current_state;
extern Sudoku* current_game;
// Добавляем extern для текущей сложности
extern char current_dif[];

int** load_random_puzzle_by_difficulty(const char* difficulty);

#define MAX_RECORDS 10

/* API для доступа к загруженным записям */
int get_record_count(void);
const char* get_record_name(int idx);
int get_record_time(int idx);

#endif