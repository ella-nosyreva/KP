#include <stdio.h>
#include <locale.h>
#include "telemetry.h"

int main(void) {
    ComponentSeries series[COMPONENTS];
    ReadStats stats;
    double q[COMPONENTS][MAX_SAMPLES];
    int states[COMPONENTS];
    int q_counts[COMPONENTS];
    int i;
    int j;
    int read_status;
    int problem_idx;
    const char* filename = "telemetry.txt";

    setlocale(LC_ALL, "RUS");
    setlocale(LC_NUMERIC, "C");

    printf("Программа контроля облачной инфраструктуры (вариант 21).\n");
    printf("Компоненты: NIC, HDD, SSD; параметры: k = %d, L = %.1f, D = %.1f.\n\n",
        PARAM_K, PARAM_L, PARAM_D);

    read_status = read_telemetry_file(filename, series, &stats);
    if (read_status == ERR_OPEN_FILE) {
        printf("Ошибка: не удалось открыть файл %s.\n", filename);
        return 1;
    }
    if (read_status == ERR_EMPTY_FILE) {
        printf("Ошибка: файл %s пуст или не содержит корректных записей.\n", filename);
        return 1;
    }

    if (stats.invalid_lines > 0) {
        printf("Предупреждение: пропущено некорректных строк: %d.\n", stats.invalid_lines);
    }
    if (stats.unknown_components > 0) {
        printf("Предупреждение: пропущено записей с неизвестным компонентом: %d.\n", stats.unknown_components);
    }
    if (stats.out_of_range > 0) {
        printf("Предупреждение: пропущено записей вне допустимого диапазона: %d.\n", stats.out_of_range);
    }
    if (read_status == ERR_OVERFLOW) {
        printf("Предупреждение: превышен лимит измерений (%d), пропущено лишних записей: %d. Обработка продолжена с загруженными данными.\n",
            MAX_SAMPLES, stats.overflow_skipped);
    }
    if (stats.invalid_lines > 0 || stats.unknown_components > 0 ||
        stats.out_of_range > 0 || read_status == ERR_OVERFLOW) {
        printf("\n");
    }

    for (i = 0; i < COMPONENTS; i++) {
        q_counts[i] = calc_growth_rate(series[i].x, q[i], series[i].count, PARAM_K);
        states[i] = check_component_state(q[i], q_counts[i], PARAM_K);

        printf("Компонент %s (загружено записей: %d, вычислено Q: %d):\n",
            series[i].name, series[i].count, q_counts[i]);
        for (j = 0; j < q_counts[i]; j++) {
            printf("  Q[%d] = %.2f%%\n", j + PARAM_K + 1, q[i][j]);
        }
        if (states[i] == STATE_GROWTH) {
            printf("  Состояние: УСТОЙЧИВЫЙ РОСТ\n\n");
        }
        else {
            printf("  Состояние: НОРМА\n\n");
        }
    }

    problem_idx = find_problem_component(states, COMPONENTS);
    if (problem_idx >= 0) {
        printf("Итог: зафиксирован инцидент (компонент %s).\n", series[problem_idx].name);
    }
    else {
        printf("Итог: инцидент не обнаружен.\n");
    }

    return 0;
}