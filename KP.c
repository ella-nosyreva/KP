#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include "telemetry.h"

static void write_report(FILE* out, const ComponentSeries series[COMPONENTS],
    double q[COMPONENTS][MAX_SAMPLES], const int q_counts[COMPONENTS],
    const int states[COMPONENTS], const ReadStats* stats,
    int read_status, int problem_idx) {
    int i, j;
    fprintf(out, "Программа контроля облачной инфраструктуры (вариант 21).\n");
    fprintf(out, "Компоненты: NIC, HDD, SSD; параметры: k = %d, L = %.1f, D = %.1f.\n\n",
        PARAM_K, PARAM_L, PARAM_D);

    if (stats != NULL) {
        if (stats->invalid_lines > 0) {
            fprintf(out, "Предупреждение: пропущено некорректных строк: %d.\n", stats->invalid_lines);
        }
        if (stats->unknown_components > 0) {
            fprintf(out, "Предупреждение: пропущено записей с неизвестным компонентом: %d.\n", stats->unknown_components);
        }
        if (stats->out_of_range > 0) {
            fprintf(out, "Предупреждение: пропущено записей вне допустимого диапазона: %d.\n", stats->out_of_range);
        }
        if (read_status == ERR_OVERFLOW) {
            fprintf(out, "Предупреждение: превышен лимит измерений (%d), пропущено лишних записей: %d.\n",
                MAX_SAMPLES, stats->overflow_skipped);
        }
        if (stats->invalid_lines > 0 || stats->unknown_components > 0 ||
            stats->out_of_range > 0 || read_status == ERR_OVERFLOW) {
            fprintf(out, "\n");
        }
    }

    for (i = 0; i < COMPONENTS; i++) {
        fprintf(out, "Компонент %s (загружено записей: %d, вычислено Q: %d):\n",
            series[i].name, series[i].count, q_counts[i]);
        for (j = 0; j < q_counts[i]; j++) {
            fprintf(out, "  Q[%d] = %.2f%%\n", j + PARAM_K + 1, q[i][j]);
        }
        fprintf(out, "  Состояние: %s\n\n",
            states[i] == STATE_GROWTH ? "УСТОЙЧИВЫЙ РОСТ" : "НОРМА");
    }

    if (problem_idx >= 0) {
        fprintf(out, "Итог: зафиксирован инцидент (компонент %s).\n", series[problem_idx].name);
    }
    else {
        fprintf(out, "Итог: инцидент не обнаружен.\n");
    }
}

int main(void) {
    ComponentSeries series[COMPONENTS];
    ReadStats stats;
    double q[COMPONENTS][MAX_SAMPLES];
    double q_last[COMPONENTS];
    int states[COMPONENTS];
    int q_counts[COMPONENTS];
    int i, read_status, problem_idx;
    const char* filename = "telemetry.txt";
    const char* report_name = "report.txt";
    FILE* f_out;

    setlocale(LC_ALL, "RUS");
    setlocale(LC_NUMERIC, "C");

    read_status = read_telemetry_file(filename, series, &stats);
    if (read_status == ERR_OPEN_FILE) {
        printf("Ошибка: не удалось открыть файл %s.\n", filename);
        return 1;
    }
    if (read_status == ERR_EMPTY_FILE) {
        printf("Ошибка: файл %s пуст или не содержит корректных записей.\n", filename);
        return 1;
    }

    for (i = 0; i < COMPONENTS; i++) {
        q_counts[i] = calc_growth_rate(series[i].x, q[i], series[i].count, PARAM_K);
        states[i] = check_component_state(q[i], q_counts[i], PARAM_K, PARAM_L);
        q_last[i] = (q_counts[i] > 0) ? q[i][q_counts[i] - 1] : 0.0;
    }

    problem_idx = find_problem_component(states, q_last, COMPONENTS, PARAM_D);

    write_report(stdout, series, q, q_counts, states, &stats, read_status, problem_idx);

    f_out = fopen(report_name, "w");
    if (f_out != NULL) {
        write_report(f_out, series, q, q_counts, states, &stats, read_status, problem_idx);
        fclose(f_out);
        printf("\nОтчёт сохранён в файл %s.\n", report_name);
    }
    else {
        printf("\nПредупреждение: не удалось записать отчёт в файл %s.\n", report_name);
    }

    return 0;
}