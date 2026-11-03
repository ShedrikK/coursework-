#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE

#include <time.h> 
#include "common.h"
//обработка вызова: окно, сообщение, клавиша, мышь
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CLOSE: PostQuitMessage(0); break;
    case WM_DESTROY: return 0;
    case WM_KEYDOWN: handle_input(wParam); break;
    default: return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_OWNDC, WindowProc, 0, 0, hInst, NULL, NULL, NULL, NULL, L"SudokuClass", NULL };
    srand((unsigned int)time(NULL));
    RegisterClassEx(&wc);

    hWnd = CreateWindowEx(0, L"SudokuClass", L"Sudoku Solver - Course Project", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 900, 900, NULL, NULL, hInst, NULL);

    ShowWindow(hWnd, nShow);
    UpdateWindow(hWnd);
    srand((unsigned int)time(NULL));
    init_opengl(hWnd);
    init_font(hDC);

    MSG msg;
    BOOL bQuit = FALSE;

    DWORD lastTime = GetTickCount();
    const DWORD frameDelay = 16;

    while (!bQuit) {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                bQuit = TRUE;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (bQuit) break;

        DWORD currentTime = GetTickCount();
        if (currentTime - lastTime >= frameDelay) {
            render_frame();
            lastTime = currentTime;
        }
        else {
            Sleep(1);
        }
    }

    destroy_font();
    cleanup_opengl();
    DestroyWindow(hWnd);
    UnregisterClass(L"SudokuClass", hInst);
    return 0;
}

