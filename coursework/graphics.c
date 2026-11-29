#define _CRT_SECURE_NO_WARNINGS
#include "common.h"

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")
#pragma comment(lib, "gdi32.lib")   

HDC hDC = NULL;
HGLRC hRC = NULL;
HWND hWnd = NULL;
GameState current_state = STATE_MENU;
Sudoku* current_game = NULL;

GLuint fontBase = 0;
BOOL fontInitialized = FALSE;

int cursor_row = 4;
int cursor_col = 4;

static DWORD game_start_tick = 0;
char current_dif[] = "easy";

void draw_cursor(void) {
    if (current_state != STATE_GAME) return;

    float cell_size = 0.2f;
    float start_x = -0.9f;
    float start_y = 0.9f;

    float x = start_x + cursor_col * cell_size;
    float y = start_y - cursor_row * cell_size - cell_size;

    glColor3f(1.0f, 1.0f, 0.0f);
    glLineWidth(4.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + cell_size, y);
    glVertex2f(x + cell_size, y + cell_size);
    glVertex2f(x, y + cell_size);
    glEnd();
}

void init_font(HDC hdc) {
    if (fontInitialized) return;
    HFONT hFont = CreateFontA(
        40, 0, 0, 0, FW_BOLD,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Arial");

    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    fontBase = glGenLists(96);
    wglUseFontBitmapsA(hdc, 32, 96, fontBase);
    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
    fontInitialized = TRUE;
}

void destroy_font(void) {
    if (fontInitialized) {
        glDeleteLists(fontBase, 96);
        fontInitialized = FALSE;
    }
}

void draw_text_gl(float x, float y, const char* text, float r, float g, float b) {
    if (!fontInitialized) init_font(wglGetCurrentDC());
    glColor3f(r, g, b);
    glRasterPos2f(x, y);

    while (*text) {
        if (*text >= 32 && *text < 128) {
            glListBase(fontBase - 32);
            glCallLists(1, GL_UNSIGNED_BYTE, text);
        }
        text++;
    }
}

void init_opengl(HWND hwnd) {
    hDC = GetDC(hwnd);

    PIXELFORMATDESCRIPTOR pfd = {
        sizeof(PIXELFORMATDESCRIPTOR),
        1,
        PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        PFD_TYPE_RGBA,
        24, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        16, 0, 0, PFD_MAIN_PLANE, 0, 0, 0, 0
    };

    int format = ChoosePixelFormat(hDC, &pfd);
    if (!format) {
        MessageBoxA(hwnd, "ChoosePixelFormat failed", "Error", MB_OK);
        return;
    }

    if (!SetPixelFormat(hDC, format, &pfd)) {
        MessageBoxA(hwnd, "SetPixelFormat failed", "Error", MB_OK);
        return;
    }

    hRC = wglCreateContext(hDC);
    if (!hRC) {
        MessageBoxA(hwnd, "wglCreateContext failed", "Error", MB_OK);
        return;
    }

    if (!wglMakeCurrent(hDC, hRC)) {
        MessageBoxA(hwnd, "wglMakeCurrent failed", "Error", MB_OK);
        return;
    }

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-1.0, 1.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);

    typedef BOOL(APIENTRY* PFNWGLSWAPINTERVALEXTPROC)(int);
    PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT = NULL;
    wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
    if (wglSwapIntervalEXT) {
        wglSwapIntervalEXT(1);
    }
}

void cleanup_opengl(void) {
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(hRC);
    ReleaseDC(hWnd, hDC);
}

void draw_grid(void) {
    glColor3f(0.0f, 0.0f, 0.0f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int i = 0; i <= 9; i++) {
        float pos = -0.9f + i * 0.2f;
        glVertex2f(pos, -0.9f); glVertex2f(pos, 0.9f);
        glVertex2f(-0.9f, pos); glVertex2f(0.9f, pos);
    }
    glEnd();

    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex2f(-0.3f, -0.9f); glVertex2f(-0.3f, 0.9f);
    glVertex2f(0.3f, -0.9f); glVertex2f(0.3f, 0.9f);
    glVertex2f(-0.9f, -0.3f); glVertex2f(0.9f, -0.3f);
    glVertex2f(-0.9f, 0.3f); glVertex2f(0.9f, 0.3f);
    glEnd();
}

void draw_numbers(void) {
    if (!current_game) return;

    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
            Square* sq = current_game->grid[i][j];

            if (sq->data.bits.value != 0) {
                char buf[2];
                sprintf(buf, "%d", sq->data.bits.value);

                float cell_size = 0.2f;
                float start_x = -0.9f;
                float start_y = 0.9f;

                float cx = start_x + j * cell_size + (cell_size / 2.0f);
                float cy = start_y - i * cell_size - (cell_size / 2.0f);
                float text_offset = 0.035f;

                if (sq->data.bits.state == CELL_FIXED) {
                    draw_text_gl(cx - text_offset, cy - text_offset, buf, 0.0f, 0.0f, 0.0f);
                }
                else if (sq->data.bits.state == CELL_SOLVED) {
                    draw_text_gl(cx - text_offset, cy - text_offset, buf, 0.0f, 0.8f, 0.0f);
                }
                else if (sq->data.bits.state == CELL_WRONG) {
                    draw_text_gl(cx - text_offset, cy - text_offset, buf, 1.0f, 0.0f, 0.0f);
                }
                else {
                    draw_text_gl(cx - text_offset, cy - text_offset, buf, 0.0f, 0.6f, 1.0f);
                }
            }
        }
    }
}
void draw_menu(void) {
    glClearColor(0.95f, 0.7f, 0.85f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    draw_text_gl(-0.5f, 0.8f, "SUDOKU", 0.8f, 0.4f, 0.9f);
    draw_text_gl(-0.5f, 0.5f, "W - Easy", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.5f, 0.3f, "D - Medium", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.5f, 0.1f, "A - Hard", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.5f, -0.2f, "P - Help", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.5f, -0.4f, "O - About", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.5f, -0.55f, "L - Records", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.5f, -0.7f, "ESC - Exit", 1.0f, 1.0f, 1.0f);
}

void draw_records(void) {
    glClearColor(0.95f, 0.7f, 0.85f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    char title[64];
    snprintf(title, sizeof(title), "TOP RECORDS (%s)", current_dif);
    draw_text_gl(-0.6f, 0.85f, "TOP RECORDS", 1.0f, 1.0f, 0.5f);

    load_records_for(current_dif);
    int cnt = get_record_count();
    float y = 0.6f;
    for (int i = 0; i < cnt; i++) {
        char buf[128];
        snprintf(buf, sizeof(buf), "%d. %s - %d s", i + 1, get_record_name(i), get_record_time(i));
        draw_text_gl(-0.8f, y, buf, 1.0f, 1.0f, 1.0f);
        y -= 0.12f;
        if (y < -0.6f) break;
    }

    if (cnt == 0)
        draw_text_gl(-0.6f, 0.4f, "No records yet", 1.0f, 1.0f, 1.0f);

    draw_text_gl(-0.8f, -0.8f, "Press ESC to return", 0.8f, 0.8f, 0.8f);
}

void draw_about(void) {
    glClearColor(0.95f, 0.7f, 0.85f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    draw_text_gl(-0.8f, 0.8f, "ABOUT PROGRAM", 1.0f, 1.0f, 0.0f);
    draw_text_gl(-0.8f, 0.6f, "Authors: Chuchalina Kapitolina & Gavrilina Anastasia", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.8f, 0.4f, "Group: 5131001/50602", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.8f, 0.2f, "Saint Petersburg Polytechnical University of Peter the Great", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.8f, 0.0f, "2026", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.8f, -0.2f, "Press ESC to return", 1.0f, 0.8f, 0.8f);
}

void draw_help(void) {
    glClearColor(0.95f, 0.7f, 0.85f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    draw_text_gl(-0.8f, 0.8f, "H - Give Hint (Green)", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.8f, 0.6f, "R - Autosolve Puzzle", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.8f, 0.4f, "Arrows - Move Cursor", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.8f, 0.2f, "Delete/Backspace - Clear Cell", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.8f, 0.0f, "Digits 1-9 - Input Number", 1.0f, 1.0f, 1.0f);
    draw_text_gl(-0.8f, -0.4f, "ESC - Back to Menu", 1.0f, 0.8f, 0.8f);
}

void render_frame(void) {
    glClearColor(0.95f, 0.7f, 0.85f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    static LARGE_INTEGER freq;
    static double total_ms;
    static int frames = 0;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);

    LARGE_INTEGER a, b;
    QueryPerformanceCounter(&a);

    switch (current_state) {
    case STATE_MENU: draw_menu(); break;
    case STATE_RECORDS: draw_records(); break;
    case STATE_ABOUT: draw_about(); break;
    case STATE_HELP: draw_help(); break;
    case STATE_GAME:
        draw_grid();
        draw_numbers();
        draw_cursor();
        break;
    }

    glFinish();
    QueryPerformanceCounter(&b);
    total_ms = (double)(b.QuadPart - a.QuadPart) * 1000 / (double)freq.QuadPart;

    if (++frames == 60) {
        char msg[64];
        snprintf(msg, sizeof(msg), "avg frame: %.3f ms\n", total_ms / frames);
        OutputDebugStringA(msg);
        total_ms = 0; 
        frames = 0;
    }
    SwapBuffers(hDC);
}

void force_redraw(void) {
    render_frame();
}

static void start_game_with_puzzle(int** puzzle) {
    if (current_game) {
        free_sudoku(current_game);
        current_game = NULL;
    }

    current_game = setUpPuzzle(puzzle);

    for (int i = 0; i < 9; i++) free(puzzle[i]);
    free(puzzle);

    pre_solve(current_game);

    if (current_game) {
        current_state = STATE_GAME;
        cursor_row = 4;
        cursor_col = 4;
        game_start_tick = GetTickCount64();
    }
}

static int is_game_completed(Sudoku* game) {
    if (!game) return 0;
    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
            Square* sq = game->grid[i][j];
            if (!sq) return 0;
            if (sq->data.bits.state != CELL_FIXED && sq->data.bits.state != CELL_SOLVED) {
                return 0;
            }
        }
    }
    return 1;
}

void handle_input(WPARAM key) {
    if (current_state == STATE_HELP || current_state == STATE_ABOUT || current_state == STATE_RECORDS) {
        current_state = STATE_MENU;
        return;
    }

    // 2. Обработка ESC
    if (key == VK_ESCAPE) {
        if (current_state == STATE_GAME) {
            if (current_game) {
                if (is_game_completed(current_game)) {
                    DWORD now = GetTickCount64();
                    int elapsed = 0;
                    if (game_start_tick != 0 && now >= game_start_tick) {
                        elapsed = (int)((now - game_start_tick) / 1000);
                    }
                    char username[64] = "Player";
                    DWORD len = (DWORD)sizeof(username);
                    if (GetUserNameA(username, &len) == 0) {
                        strncpy(username, "Player", sizeof(username));
                        username[sizeof(username) - 1] = '\0';
                    }
                    save_record(username, elapsed, current_dif);
                    char msg[128];
                    snprintf(msg, sizeof(msg), "Record saved: %s - %d s", username, elapsed);
                    MessageBoxA(NULL, msg, "Record", MB_OK);
                }

                free_sudoku(current_game);
                current_game = NULL;
            }
            current_state = STATE_MENU;
            return;
        }
        else {
            PostQuitMessage(0);
            return;
        }
    }

    // 3. Главное меню (STATE_MENU)
    if (current_state == STATE_MENU) {
        if (key == 'W' || key == 'w') {
            if (current_game) free_sudoku(current_game);
            current_game = start_game("easy");
            if (current_game) {
                current_state = STATE_GAME;
                cursor_row = 4;
                cursor_col = 4;
                game_start_tick = GetTickCount64();
                strncpy(current_dif, "easy", sizeof(current_dif));
            }
        }
        else if (key == 'D' || key == 'd') {
            if (current_game) free_sudoku(current_game);
            current_game = start_game("medium");
            if (current_game) {
                current_state = STATE_GAME;
                cursor_row = 4;
                cursor_col = 4;
                game_start_tick = GetTickCount64();
                strncpy(current_dif, "medium", sizeof(current_dif));
            }
        }
        else if (key == 'A' || key == 'a') {
            if (current_game) free_sudoku(current_game);
            current_game = start_game("hard");
            if (current_game) {
                current_state = STATE_GAME;
                cursor_row = 4;
                cursor_col = 4;
                game_start_tick = GetTickCount64();
                strncpy(current_dif, "hard", sizeof(current_dif));
            }
        }
        // Вызов Help по P или F1
        else if (key == 'P' || key == 'p' || key == VK_F1) {
            current_state = STATE_HELP;
        }
        // Вызов About по O или F2
        else if (key == 'O' || key == 'o' || key == VK_F2) {
            current_state = STATE_ABOUT;
        }
        else if (key == 'L' || key == 'l') {
            current_state = STATE_RECORDS;
        }
        return;
    }

    // 4. Игровой процесс (STATE_GAME)
    if (current_state == STATE_GAME) {
        // Навигация
        if (key == VK_UP && cursor_row > 0) cursor_row--;
        else if (key == VK_DOWN && cursor_row < 8) cursor_row++;
        else if (key == VK_LEFT && cursor_col > 0) cursor_col--;
        else if (key == VK_RIGHT && cursor_col < 8) cursor_col++;

        // Ввод цифр (1-9)
        if (current_game && (key >= '1' && key <= '9')) {
            int val = key - '0';
            Square* sq = current_game->grid[cursor_row][cursor_col];

            if (sq->data.bits.state != CELL_FIXED) {
                sq->data.bits.value = val;

                if (current_game->solution_ready && val == current_game->solution[cursor_row][cursor_col]) {
                    sq->data.bits.state = CELL_SOLVED;
                }
                else {
                    sq->data.bits.state = CELL_WRONG;
                }
            }
        }
        // Очистка клетки
        else if (current_game && (key == VK_BACK || key == VK_DELETE)) {
            Square* sq = current_game->grid[cursor_row][cursor_col];
            if (sq->data.bits.state != CELL_FIXED) {
                sq->data.bits.value = 0;
                sq->data.bits.state = CELL_EMPTY;
            }
        }
        // Подсказка (H)
        else if (key == 'H' || key == 'h') {
            if (current_game) {
                give_hint(current_game);
            }
        }
        // Авторешение (R)
        else if (key == 'R' || key == 'r') {                    // можно обойтись без повторного решения 
            if (current_game) {
                solve_sudoku(current_game);
            }
        }
        // Просмотр справок прямо во время игры (по желанию)
        else if (key == 'P' || key == 'p') {
            current_state = STATE_HELP;
        }
        else if (key == 'O' || key == 'o') {
            current_state = STATE_ABOUT;
        }
        return;
    }
}