#define _CRT_SECURE_NO_WARNINGS
#include "common.h"

typedef struct {
    char name[32];
    int time;
} Record;

static Record records[MAX_RECORDS];
static int records_count = 0;
static DWORD game_start_tick = 0;

static void make_records_filename(const char* difficulty, char* out, int outlen) {
    if (!difficulty) difficulty = "unknown";
    char buf[64];
    size_t i;
    for (i = 0; i < sizeof(buf) - 1 && difficulty[i]; ++i) {
        char c = difficulty[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c == '-' || c == '_'))
            buf[i] = c;
        else
            buf[i] = '_';
    }
    buf[i] = '\0';
    snprintf(out, outlen, "records_%s.txt", buf);
    out[outlen - 1] = '\0';
}

Sudoku* start_game(const char* difficulty) {
    int** puzzle = load_random_puzzle_by_difficulty(difficulty);
    if (!puzzle) {
        MessageBoxA(NULL, "Не удалось загрузить головоломку!", "Ошибка", MB_OK);
        return NULL;
    }

    Sudoku* game = setUpPuzzle(puzzle);

    for (int i = 0; i < 9; i++) free(puzzle[i]);
    free(puzzle);

    pre_solve(game);

    return game;
}

void save_record(const char* name, int time, const char* difficulty) {
    char fname[MAX_PATH];
    make_records_filename(difficulty, fname, sizeof(fname));

    FILE* f = fopen(fname, "a");
    if (f) {
        fprintf(f, "%s %d\n", name, time);
        fclose(f);
    }
    load_records_for(difficulty);
}

void load_records_for(const char* difficulty) {
    char fname[MAX_PATH];
    make_records_filename(difficulty, fname, sizeof(fname));

    FILE* f = fopen(fname, "r");
    if (!f) {
        f = fopen(fname, "w");
        if (f) fclose(f);
        records_count = 0;
        return;
    }

    records_count = 0;
    char name_buf[32];
    int t;
    while (records_count < MAX_RECORDS && fscanf(f, "%31s %d", name_buf, &t) == 2) {
        strncpy(records[records_count].name, name_buf, sizeof(records[records_count].name) - 1);
        records[records_count].name[sizeof(records[records_count].name) - 1] = '\0';
        records[records_count].time = t;
        records_count++;
    }
    fclose(f);

    for (int i = 0; i < records_count - 1; i++) {
        for (int j = i + 1; j < records_count; j++) {
            if (records[j].time < records[i].time) {
                Record tmp = records[i];
                records[i] = records[j];
                records[j] = tmp;
            }
        }
    }
}

int get_record_count(void) {
    return records_count;
}

const char* get_record_name(int idx) {
    if (idx < 0 || idx >= records_count) return "";
    return records[idx].name;
}

int get_record_time(int idx) {
    if (idx < 0 || idx >= records_count) return 0;
    return records[idx].time;
}