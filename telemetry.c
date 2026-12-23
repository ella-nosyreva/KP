#define _CRT_SECURE_NO_WARNINGS

#include "telemetry.h"
#include <stdio.h>
#include <string.h>

int read_telemetry_file(const char* filename, ComponentSeries series[COMPONENTS], ReadStats* stats) {
    FILE* file;
    char code[TOKEN_LEN];
    int time_val;
    double x_val;
    int idx;
    int valid_records;
    int overflow_flag;
    int scan_res;
    int ch;
    int i;
    const char* names[COMPONENTS] = { "NIC", "HDD", "SSD" };

    if (stats != NULL) {
        stats->invalid_lines = 0;
        stats->unknown_components = 0;
        stats->out_of_range = 0;
        stats->overflow_skipped = 0;
    }

    for (i = 0; i < COMPONENTS; i++) {
        snprintf(series[i].name, NAME_LEN, "%s", names[i]);
        series[i].count = 0;
    }

    file = fopen(filename, "r");
    if (file == NULL) {
        return ERR_OPEN_FILE;
    }

    valid_records = 0;
    overflow_flag = 0;

    while ((scan_res = fscanf(file, "%63s %d %lf", code, &time_val, &x_val)) != EOF) {
        if (scan_res != 3) {
            if (stats != NULL) {
                stats->invalid_lines++;
            }
            while ((ch = fgetc(file)) != EOF && ch != '\n') {
            }
            continue;
        }

        idx = find_component_index(series, code);
        if (idx < 0) {
            if (stats != NULL) {
                stats->unknown_components++;
            }
            continue;
        }

        if (time_val <= 0 || x_val <= 0.0 || x_val > 100.0) {
            if (stats != NULL) {
                stats->out_of_range++;
            }
            continue;
        }

        if (series[idx].count >= MAX_SAMPLES) {
            overflow_flag = 1;
            if (stats != NULL) {
                stats->overflow_skipped++;
            }
            continue;
        }

        series[idx].time_marks[series[idx].count] = time_val;
        series[idx].x[series[idx].count] = x_val;
        series[idx].count++;
        valid_records++;
    }

    fclose(file);

    if (valid_records == 0) {
        return ERR_EMPTY_FILE;
    }

    if (overflow_flag) {
        return ERR_OVERFLOW;
    }

    return ERR_OK;
}

int find_component_index(const ComponentSeries series[COMPONENTS], const char* code) {
    int i;

    for (i = 0; i < COMPONENTS; i++) {
        if (strcmp(series[i].name, code) == 0) {
            return i;
        }
    }

    return -1;
}

int calc_growth_rate(const double* x, double* q, int size, int k) {
    int j;
    int count;

    count = 0;
    if (x == NULL || q == NULL || k <= 0 || size <= k) {
        return 0;
    }

    for (j = k; j < size; j++) {
        if (x[j - k] == 0.0) {
            q[count] = 0.0;
        }
        else {
            q[count] = PCT_SCALE * (x[j] - x[j - k]) / x[j - k];
        }
        count++;
    }

    return count;
}

int check_component_state(const double* q, int n, int k) {
    int j;

    if (q == NULL || k <= 0 || n < k) {
        return STATE_NORMAL;
    }

    for (j = n - k + 1; j < n; j++) {
        if (q[j] <= q[j - 1]) {
            return STATE_NORMAL;
        }
    }

    return STATE_GROWTH;
}

int find_problem_component(const int states[COMPONENTS], int count) {
    int i;
    int problem_count;
    int problem_idx;

    problem_count = 0;
    problem_idx = -1;

    for (i = 0; i < count; i++) {
        if (states[i] == STATE_GROWTH) {
            problem_count++;
            problem_idx = i;
        }
    }

    if (problem_count == 1) {
        return problem_idx;
    }

    return -1;
}