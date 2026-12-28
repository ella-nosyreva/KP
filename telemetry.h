#ifndef TELEMETRY_H
#define TELEMETRY_H

#define COMPONENTS 3
#define MAX_SAMPLES 64
#define NAME_LEN 8
#define TOKEN_LEN 64

#define PARAM_K 3
#define PARAM_L 1.0
#define PARAM_D 10.0
#define PCT_SCALE 100.0

#define STATE_NORMAL 0
#define STATE_GROWTH 1

#define ERR_OK 0
#define ERR_OPEN_FILE -1
#define ERR_EMPTY_FILE -2
#define ERR_OVERFLOW -3

typedef struct {
    char name[NAME_LEN];
    int time_marks[MAX_SAMPLES];
    double x[MAX_SAMPLES];
    int count;
} ComponentSeries;

typedef struct {
    int invalid_lines;
    int unknown_components;
    int out_of_range;
    int overflow_skipped;
} ReadStats;

typedef struct {
    int time;
    int type;
    int first;
    int second;
} Incident;

int read_telemetry_file(const char* filename, ComponentSeries series[COMPONENTS], ReadStats* stats);
int find_component_index(const ComponentSeries series[COMPONENTS], const char* code);
int calc_growth_rate(const double* x, double* q, int size, int k);
int check_component_state(const double* q, int n, int k, double min_step);
int find_problem_component(const int states[COMPONENTS], const double q_last[COMPONENTS], int count, double min_amplitude);

#endif