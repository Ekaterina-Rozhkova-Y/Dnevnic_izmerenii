
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include "diary.h"


static int parse_line(const char* line, double** out, int* cnt)
{
    int cap = 4, n = 0;
    double* vals;
    const char* p = line;

    vals = (double*)malloc(cap * sizeof(double));
    if (vals == NULL) return -2;

    for (;;) {
        char* end;
        double v;

  
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (*p == '\0') break;

        v = strtod(p, &end);
        if (end == p) {            
            free(vals);
            return -1;
        }

        if (n == cap) {           
            double* tmp = (double*)realloc(vals, cap * 2 * sizeof(double));
            if (tmp == NULL) {
                free(vals);
                return -2;
            }
            vals = tmp;
            cap *= 2;
        }
        vals[n++] = v;
        p = end;
    }

    if (n == 0) {                  
        free(vals);
        return -1;
    }
    *out = vals;
    *cnt = n;
    return 0;
}


int load_measurements(const char* filename,
    double*** measurements, int** counts, int* days)
{
    FILE* f;
    char line[LINE_MAX_LEN];
    double** m = NULL;
    int* c = NULL;
    int d = 0, cap = 8, lineno = 0;

    f = fopen(filename, "r");
    if (f == NULL) return DIARY_ERR_OPEN;

    m = (double**)malloc(cap * sizeof(double*));
    c = (int*)malloc(cap * sizeof(int));
    if (m == NULL || c == NULL) {
        free(m);
        free(c);
        fclose(f);
        return DIARY_ERR_MEM;
    }

    while (fgets(line, sizeof(line), f) != NULL) {
        double* vals;
        int n, rc, i;

        lineno++;
        rc = parse_line(line, &vals, &n);
        if (rc != 0) {
            printf("Ошибка в строке %d файла: %s\n", lineno,
                rc == -1 ? "нет измерений или нечисловые данные"
                : "не хватило памяти");
            for (i = 0; i < d; i++) free(m[i]);
            free(m);
            free(c);
            fclose(f);
            return (rc == -1) ? DIARY_ERR_DATA : DIARY_ERR_MEM;
        }

        if (d == cap) {            
            double** tm = (double**)realloc(m, cap * 2 * sizeof(double*));
            int* tc = (int*)realloc(c, cap * 2 * sizeof(int));
            if (tm == NULL || tc == NULL) {
                if (tm == NULL) free(tm);
                else free(tc);
                for (i = 0; i < d; i++) free(m[i]);
                free(m);
                free(c);
                fclose(f);
                return DIARY_ERR_MEM;
            }
            m = tm;
            c = tc;
            cap *= 2;
        }

        m[d] = vals;
        c[d] = n;
        d++;
    }
    fclose(f);

    if (d == 0) {                 
        free(m);
        free(c);
        return DIARY_ERR_EMPTY;
    }

    *measurements = m;
    *counts = c;
    *days = d;
    return DIARY_OK;
}


void free_diary(double** measurements, int* counts, int days)
{
    int i;

    if (measurements == NULL) return;
    for (i = 0; i < days; i++) free(measurements[i]);
    free(measurements);
    free(counts);
}


void print_diary(double** measurements, const int* counts, int days)
{
    int i, j;

    for (i = 0; i < days; i++) {
        printf("День %d:", i + 1);
        for (j = 0; j < counts[i]; j++)
            printf(" %g", measurements[i][j]);
        printf("\n");
    }
}


double calculate_day_average(const double* values, int count)
{
    double sum = 0.0;
    int j;

    if (count <= 0) return 0.0;
    for (j = 0; j < count; j++) sum += values[j];
    return sum / count;
}


double calculate_total_average(double** measurements, const int* counts, int days)
{
    double sum = 0.0;
    int i, j, total = 0;

    for (i = 0; i < days; i++)
        for (j = 0; j < counts[i]; j++) {
            sum += measurements[i][j];
            total++;
        }
    return (total > 0) ? sum / total : 0.0;
}


void analyze_day(double** measurements, const int* counts, int days, int day)
{
    double min, max;
    int j;

    if (day < 1 || day > days) {
        printf("Нет такого дня\n");
        return;
    }
    if (counts[day - 1] == 0) {
        printf("В дне %d нет измерений\n", day);
        return;
    }

    min = max = measurements[day - 1][0];
    for (j = 1; j < counts[day - 1]; j++) {
        if (measurements[day - 1][j] < min) min = measurements[day - 1][j];
        if (measurements[day - 1][j] > max) max = measurements[day - 1][j];
    }

    printf("День %d: измерений %d, минимум %g, максимум %g, среднее %.3f\n",
        day, counts[day - 1], min, max,
        calculate_day_average(measurements[day - 1], counts[day - 1]));
}


void print_total_stats(double** measurements, const int* counts, int days)
{
    int i, j, total = 0, dmax = 0, dmin = 0;
    double gmin, gmax, avg;

    if (days == 0) {
        printf("Дневник пуст\n");
        return;
    }

    gmin = gmax = measurements[0][0];
    for (i = 0; i < days; i++) {
        total += counts[i];
        for (j = 0; j < counts[i]; j++) {
            if (measurements[i][j] < gmin) gmin = measurements[i][j];
            if (measurements[i][j] > gmax) gmax = measurements[i][j];
        }
    }

    for (i = 1; i < days; i++) {
        avg = calculate_day_average(measurements[i], counts[i]);
        if (avg > calculate_day_average(measurements[dmax], counts[dmax])) dmax = i;
        if (avg < calculate_day_average(measurements[dmin], counts[dmin])) dmin = i;
    }

    printf("Всего измерений: %d\n", total);
    printf("Минимум за весь период: %g\n", gmin);
    printf("Максимум за весь период: %g\n", gmax);
    printf("Среднее по всем измерениям: %.3f\n",
        calculate_total_average(measurements, counts, days));
    printf("День с наибольшим средним: %d (%.3f)\n", dmax + 1,
        calculate_day_average(measurements[dmax], counts[dmax]));
    printf("День с наименьшим средним: %d (%.3f)\n", dmin + 1,
        calculate_day_average(measurements[dmin], counts[dmin]));
}


void find_above_threshold(double** measurements, const int* counts,
    int days, double threshold)
{
    int i, j, found = 0;

    for (i = 0; i < days; i++)
        for (j = 0; j < counts[i]; j++)
            if (measurements[i][j] > threshold) {
                printf("День %d: %g\n", i + 1, measurements[i][j]);
                found++;
            }
    if (!found) printf("Значений выше %g нет\n", threshold);
}


void find_max_value(double** measurements, const int* counts, int days)
{
    int i, j;
    double max;

    if (days == 0) {
        printf("Дневник пуст\n");
        return;
    }

    max = measurements[0][0];
    for (i = 0; i < days; i++)
        for (j = 0; j < counts[i]; j++)
            if (measurements[i][j] > max) max = measurements[i][j];

    for (i = 0; i < days; i++)
        for (j = 0; j < counts[i]; j++)
            if (measurements[i][j] == max)
                printf("Максимум %g — день %d\n", max, i + 1);
}


void find_days_above_avg(double** measurements, const int* counts,
    int days, double threshold)
{
    int i, found = 0;

    for (i = 0; i < days; i++)
        if (calculate_day_average(measurements[i], counts[i]) > threshold) {
            printf("День %d: среднее %.3f\n", i + 1,
                calculate_day_average(measurements[i], counts[i]));
            found++;
        }
    if (!found) printf("Дней со средним выше %g нет\n", threshold);
}


int add_measurement(double** measurements, int* counts,
    int days, int day, double value)
{
    double* tmp;

    if (day < 1 || day > days) return -1;

    tmp = (double*)realloc(measurements[day - 1],
        (counts[day - 1] + 1) * sizeof(double));
    if (tmp == NULL) return -2;

    measurements[day - 1] = tmp;
    measurements[day - 1][counts[day - 1]] = value;
    counts[day - 1]++;
    return 0;
}
