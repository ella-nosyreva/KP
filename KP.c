#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>

#define COMPONENTS 3
#define N 5
#define K 3
#define NAME_LEN 4
#define PCT_SCALE 100.0

#define STATE_NO_DATA -1
#define STATE_NORMAL   0
#define STATE_GROWTH   1

typedef struct {
    char name[NAME_LEN];
    double x[N];
} Component;

typedef struct {
    int time;
    int type;
    int first;
    int second;
} Incident;

void print_greeting(void);
void fill_test_data(Component c[COMPONENTS]);
int calc_growth_rate(const double x[N], double q[N], int size, int k);
int check_state(const double q[N], int n, int k);
void print_component_state(const char* name, const double q[N], int n, int k, int state);
int check_incident(const int states[COMPONENTS], int count, int* problem_idx);

int main(void) {
    Component c[COMPONENTS];
    double q[COMPONENTS][N];
    int states[COMPONENTS];
    int i;
    int n;
    int has_incident;
    int problem_idx;

    setlocale(LC_ALL, "RUS");

    print_greeting();
    fill_test_data(c);

    for (i = 0; i < COMPONENTS; i++) {
        n = calc_growth_rate(c[i].x, q[i], N, K);
        states[i] = check_state(q[i], n, K);
        print_component_state(c[i].name, q[i], n, K, states[i]);
    }

    problem_idx = -1;
    has_incident = check_incident(states, COMPONENTS, &problem_idx);

    if (has_incident && problem_idx >= 0) {
        printf("Итог: обнаружен инцидент (компонент %s).\n", c[problem_idx].name);
    }
    else {
        printf("Итог: инцидент не обнаружен.\n");
    }

    return 0;
}

void print_greeting(void) {
    printf("Программа контроля состояния компонентов облачной инфраструктуры.\n");
    printf("Вариант 21. Компоненты: NIC, HDD, SSD (N = %d, k = %d).\n\n", N, K);
}

void fill_test_data(Component c[COMPONENTS]) {
    Component init_data[COMPONENTS] = {
        {"NIC", {45.5, 46.0, 46.5, 47.0, 52.9}},
        {"HDD", {55.6, 53.6, 57.0, 55.0, 53.0}},
        {"SSD", {33.9, 33.1, 32.4, 31.6, 30.9}}
    };
    int i;
    int j;

    for (i = 0; i < COMPONENTS; i++) {
        for (j = 0; j < NAME_LEN; j++) {
            c[i].name[j] = init_data[i].name[j];
        }
        for (j = 0; j < N; j++) {
            c[i].x[j] = init_data[i].x[j];
        }
    }
}

int calc_growth_rate(const double x[N], double q[N], int size, int k) {
    int j;
    int count;

    count = 0;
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

int check_state(const double q[N], int n, int k) {
    int j;

    if (n < k) {
        return STATE_NO_DATA;
    }

    for (j = n - k + 1; j < n; j++) {
        if (q[j] <= q[j - 1]) {
            return STATE_NORMAL;
        }
    }

    return STATE_GROWTH;
}

void print_component_state(const char* name, const double q[N], int n, int k, int state) {
    int j;

    printf("Компонент %s:\n", name);
    for (j = 0; j < n; j++) {
        printf("  Q[%d] = %.2f%%\n", j + k + 1, q[j]);
    }

    if (state == STATE_NO_DATA) {
        printf("  Состояние: НОРМА (недостаточно данных: получено %d из %d значений Q)\n\n", n, k);
    }
    else if (state == STATE_GROWTH) {
        printf("  Состояние: УСТОЙЧИВЫЙ РОСТ\n\n");
    }
    else {
        printf("  Состояние: НОРМА\n\n");
    }
}

int check_incident(const int states[COMPONENTS], int count, int* problem_idx) {
    int i;
    int problems;

    problems = 0;
    *problem_idx = -1;

    for (i = 0; i < count; i++) {
        if (states[i] == STATE_GROWTH) {
            problems++;
            *problem_idx = i;
        }
    }

    if (problems == 1) {
        return 1;
    }

    *problem_idx = -1;
    return 0;
}