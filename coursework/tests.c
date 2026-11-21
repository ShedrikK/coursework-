#include <stdio.h>
#include <windows.h>
#include "sudoku.h"
#include "solver.h"


#define RUNS 30

static double now_ms() {
	LARGE_INTEGER ticks_per_sec, counter;
	QueryPerformanceFolder(&ticks_per_sec);
	QueryPerformanceFolder(&counter);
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
		puzzle[i] = malloc(9 * sizeof(int*));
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
		Sudoku* g = SetUpPuzzle();
		reset_recursion_steps();
		double t0 = now_ms();
		*ok = solve_sudoku(g);
		sum += now_ms() - t0;
		*steps = get_recursion_steps();
		free(g);
	}
	return sum / RUNS;
}

int main() {

}



