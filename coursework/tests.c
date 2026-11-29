#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <windows.h>
#include "sudoku.h"
#include "solver.h"
#include "sudoku.h"


#define RUNS 30

static double now_ms() {
	LARGE_INTEGER ticks_per_sec, counter;
	QueryPerformanceFrequency(&ticks_per_sec);
	QueryPerformanceCounter(&counter);
	return (double)counter.QuadPart * 1000.0 / (double)ticks_per_sec.QuadPart;
}

static int** rpuzzle(const char* path) {
	FILE* f = fopen(path, "r");
	if (!f) return NULL;

	int** puzzle = malloc(9 * sizeof(int*));
	if (!puzzle) {
		fclose(f);
		return NULL;
	}

	for (int i = 0; i < 9; i++) {
		puzzle[i] = malloc(9 * sizeof(int));
		for (int j = 0; j < 9; j++) {
			if (fscanf(f, "%d", &puzzle[i][j]) != 1 || puzzle[i][j] < 0 || puzzle[i][j] > 9) {
				for (int k = 0; k <= i; k++) {
					free(puzzle[k]);
					free(puzzle);
					fclose(f);
					return NULL;
				}
			}
		}
	}

	fclose(f);
	return puzzle;
}

static void free_puzzle(int** p) {
	for (int i = 0; i < 9; i++) free(p[i]);
	free(p);
}


static double test_one(int** p, int* steps, int* ok) {
	double sum = 0;
	for (int r = 0; r < RUNS; r++) {
		Sudoku* g = setUpPuzzle(p);
		reset_recursion_steps();
		double t0 = now_ms();
		*ok = solve_sudoku(g);
		sum += now_ms() - t0;
		*steps = get_recursion_steps();
		free_puzzle(g);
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
	printf("%-24s %10s %12s\n", "file", "avg,ms", "steps");

	double total_time = 0;
	long long total_steps = 0;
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

		int steps = 0;
		int ok = 0;
		double avg = test_one(p, &steps, &ok);
		printf("%-24s %10.3f %12d %s\n", fd.cFileName, avg, steps, ok ? "" : "(NOT SOLVED)");

		total_time += avg;
		total_steps += steps;
		count++;
		free_puzzle(p);
	} while (FindNextFileA(h, &fd));

	FindClose(h);

	if (count > 0)
		printf("average by %s: %.3f ms %lld steps (files: %d)\n", difficulty, total_time / count, total_steps / count, count);
}

static void test_load() {
	double t0 = now_ms();
	for (int i = 0; i < 200; i++) {
		int** p = load_random_puzzle_by_difficult("hard");
		free_puzzle(p);
	}
	printf("load_random_puzzle: %.3f ms\n", (now_ms() - t0) / 200);
}

static void test_start(int** p) {
	double t0 = now_ms();
	for (int i = 0; i < RUNS; i++) {
		Sudoku* g = setUpPuzzle(p);
		pre_solve(g);
		free_sudoku(g);
	}
	printf("setUp + pre_solve: %.3f ms\n", (now_ms() - t0 / RUNS));
}
int main() {
	test_folder("easy");
	test_folder("medium");
	test_folder("hard");
	return 0;
}



