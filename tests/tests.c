#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <windows.h>
#include "sudoku.h"
#include "solver.h"

#define RUNS 30

extern int** load_random_puzzle_by_difficulty(const char*);
int pre_solve(Sudoku*);

static double now_ms(void) {
	static LARGE_INTEGER freq;
	LARGE_INTEGER counter;
	if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
	QueryPerformanceCounter(&counter);
	return (double)counter.QuadPart * 1000.0 / (double)freq.QuadPart;
}

static int** rpuzzle(const char* path) {
	FILE* f = fopen(path, "r");
	if (!f) return NULL;
	int** p = calloc(9, sizeof(int*));
	for (int i = 0; i < 9; i++) {
		p[i] = malloc(9 * sizeof(int));
		for (int j = 0; j < 9; j++) {
			if (fscanf(f, "%d", &p[i][j]) != 1 || p[i][j] < 0 || p[i][j] > 9) {
				for (int k = 0; k < 9; k++) free(p[k]);
				free(p); fclose(f);
				return NULL;
			}
		}
	}
	fclose(f);
	return p;
}

static void free_puzzle(int** p) {
	if (!p) return;
	for (int i = 0; i < 9; i++) free(p[i]);
	free(p);
}

static int is_valid_solution(Sudoku* g) {
	for (int i = 0; i < 9; i++) {
		int row = 0, col = 0, box = 0;
		for (int j = 0; j < 9; j++) {
			int a = g->grid[i][j]->data.bits.value;
			int b = g->grid[j][i]->data.bits.value;
			int c = g->grid[(i / 3) * 3 + j / 3][(i % 3) * 3 + j % 3]->data.bits.value;
			if (!a || !b || !c) return 0;
			row |= 1 << a; col |= 1 << b; box |= 1 << c;
		}
		if (row != 0x3FE || col != 0x3FE || box != 0x3FE) return 0;
	}
	return 1;
}

static double test_one(int** p, int* steps, long long* calls, int* ok) {
	double sum = 0;
	for (int r = 0; r < RUNS; r++) {
		Sudoku* g = setUpPuzzle(p);
		reset_recursion_steps();
		reset_is_valid_calls();
		double t0 = now_ms();
		*ok = solve_sudoku(g);
		sum += now_ms() - t0;                    // время записано
		*steps = get_recursion_steps();
		*calls = get_is_valid_calls();
		if (*ok && !is_valid_solution(g)) *ok = 0;  // проверка после замера
		free_sudoku(g);
	}
	return sum / RUNS;
}

static void test_folder(const char* difficulty) {
	char pattern[MAX_PATH];
	snprintf(pattern, sizeof(pattern), "puzzles/%s/*.txt", difficulty);

	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA(pattern, &fd);
	if (h == INVALID_HANDLE_VALUE) {
		printf("[%s] folder is empty\n", difficulty);
		return;
	}

	printf("\n--- %s ---\n", difficulty);
	printf("%-24s %10s %12s %14s\n", "file", "avg,ms", "steps", "is_valid calls");

	double total_time = 0;
	long long total_steps = 0, total_calls = 0;
	int count = 0;

	do {
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;

		char path[MAX_PATH];
		snprintf(path, sizeof(path), "puzzles/%s/%s", difficulty, fd.cFileName);

		int** p = rpuzzle(path);
		if (!p) {
			printf("%-24s Read error\n", fd.cFileName);
			continue;
		}

		int steps = 0, ok = 0;
		long long calls = 0;
		double avg = test_one(p, &steps, &calls, &ok);
		printf("%-24s %10.3f %12d %14lld %s\n",
			fd.cFileName, avg, steps, calls, ok ? "" : "(NOT SOLVED)");

		total_time += avg;
		total_steps += steps;
		total_calls += calls;
		count++;
		free_puzzle(p);
	} while (FindNextFileA(h, &fd));

	FindClose(h);

	if (count > 0)
		printf("average by %s: %.3f ms, %lld steps, %lld is_valid calls (files: %d)\n",
			difficulty, total_time / count, total_steps / count, total_calls / count, count);
}

static void test_load(void) {
	double t0 = now_ms();
	for (int i = 0; i < 200; i++) {
		int** p = load_random_puzzle_by_difficulty("hard");
		free_puzzle(p);
	}
	printf("\nload_random_puzzle (hard): %.3f ms\n", (now_ms() - t0) / 200);
}

static void test_start(void) {
	double t0 = now_ms();
	for (int i = 0; i < RUNS; i++) {
		int** p = load_random_puzzle_by_difficulty("hard");
		Sudoku* g = setUpPuzzle(p);
		pre_solve(g);
		free_sudoku(g);
		free_puzzle(p);
	}
	printf("setUp + pre_solve (hard): %.3f ms\n", (now_ms() - t0) / RUNS);
}

int main(void) {
	srand(1);
	test_folder("easy");
	test_folder("medium");
	test_folder("hard");
	test_load();
	test_start();
	getchar();
	return 0;
}