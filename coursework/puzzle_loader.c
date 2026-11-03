#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

extern int** createPuzzle(void);


static char** get_puzzle_files(const char* folder, int* count) {
    char searchPath[MAX_PATH];
    snprintf(searchPath, MAX_PATH, "%s/*.txt", folder);

    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(searchPath, &findData);
    *count = 0;
    char** files = NULL;

    if (hFind == INVALID_HANDLE_VALUE) return NULL;

    do {
        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;

        const char* filename = findData.cFileName;
        size_t len = strlen(filename);
        if (len < 5 || strcmp(filename + len - 4, ".txt") != 0) continue;

        files = realloc(files, (*count + 1) * sizeof(char*));
        if (!files) {
            FindClose(hFind);
            return NULL;
        }

        files[*count] = malloc(MAX_PATH);
        if (!files[*count]) {
            FindClose(hFind);
            return NULL;
        }

        snprintf(files[*count], MAX_PATH, "%s/%s", folder, findData.cFileName);
        (*count)++;
    } while (FindNextFileA(hFind, &findData));

    FindClose(hFind);
    return files;
}

// Чтение поля 9x9 из файлика
static int** parse_puzzle_file(const char* filepath) {
    FILE* f = fopen(filepath, "r");
    if (!f) return NULL;

    int** puzzle = malloc(9 * sizeof(int*));
    if (!puzzle) {
        fclose(f);
        return NULL;
    }

    for (int i = 0; i < 9; i++) {
        puzzle[i] = malloc(9 * sizeof(int));
        if (!puzzle[i]) {
            for (int j = 0; j < i; j++) free(puzzle[j]);
            free(puzzle);
            fclose(f);
            return NULL;
        }

        for (int j = 0; j < 9; j++) {
            if (fscanf(f, "%d", &puzzle[i][j]) != 1 || puzzle[i][j] < 0 || puzzle[i][j] > 9) {
                for (int k = 0; k <= i; k++) free(puzzle[k]);
                free(puzzle);
                fclose(f);
                return NULL;
            }
        }
    }
    fclose(f);
    return puzzle;
}

// Загрузка случайного пазла по сложности
int** load_random_puzzle_by_difficulty(const char* difficulty) {
    char folder[MAX_PATH];
    snprintf(folder, MAX_PATH, "puzzles/%s", difficulty);

    int count = 0;
    char** files = get_puzzle_files(folder, &count);

    if (count == 0 || files == NULL) {
        MessageBoxA(NULL, "Нет пазлов для этого уровня.\nИспользуется стандартный.", "Внимание", MB_OK | MB_ICONWARNING);
        return createPuzzle();
    }

    int idx = rand() % count;
    int** puzzle = parse_puzzle_file(files[idx]);

    for (int i = 0; i < count; i++) free(files[i]);
    free(files);

    if (!puzzle) {
        MessageBoxA(NULL, "Ошибка чтения файла пазла.\nИспользуется стандартный.", "Ошибка", MB_OK | MB_ICONERROR);
        return createPuzzle();
    }

    return puzzle;
}