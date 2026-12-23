#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include "diary.h"

/*
 * parse_line — разбирает одну строку файла на массив чисел.
 *
 * Параметры:
 *   line — строка, прочитанная из файла;
 *   out  — адрес указателя, куда записывается выделенный массив значений;
 *   cnt  — адрес переменной, куда записывается количество значений.
 *
 * Возвращаемое значение:
 *    0 — строка успешно разобрана;
 *   -1 — в строке нет чисел или встречаются нечисловые данные;
 *   -2 — не хватило памяти.
 *
 * Память: выделяет массив vals и при необходимости расширяет его
 * через realloc. Владелец массива — вызывающая функция, она обязана
 * освободить память вызовом free.
 *
 * Ошибки: при ошибке разбора или нехватке памяти вся выделенная внутри
 * память освобождается; out и cnt при этом не изменяются.
 */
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

        /* пропускаем пробелы и переводы строк */
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (*p == '\0') break;

        v = strtod(p, &end);
        if (end == p) {            /* нечисловые данные в строке */
            free(vals);
            return -1;
        }

        if (n == cap) {            /* массив переполнен — расширяем */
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

    if (n == 0) {                  /* в строке не оказалось чисел */
        free(vals);
        return -1;
    }
    *out = vals;
    *cnt = n;
    return 0;
}

/*
 * load_measurements — загружает дневник из текстового файла.
 *
 * Каждая строка файла — один день; значения внутри строки разделяются
 * пробелами или табуляцией, десятичный разделитель — точка.
 * Строки, состоящие только из пробелов, пропускаются.
 *
 * Параметры:
 *   filename     — имя файла данных;
 *   measurements — адрес указателя на массив дней (записывается здесь);
 *   counts       — адрес указателя на массив количеств измерений по дням;
 *   days         — адрес переменной, куда записывается число дней.
 *
 * Возвращаемое значение:
 *   DIARY_OK        — загрузка прошла успешно;
 *   DIARY_ERR_OPEN  — файл не удалось открыть;
 *   DIARY_ERR_DATA  — в файле некорректная строка (номер строки
 *                     выводится на экран);
 *   DIARY_ERR_MEM   — не хватило памяти;
 *   DIARY_ERR_EMPTY — в файле нет ни одной строки с числами.
 *
 * Память: выделяет массивы measurements и counts, а также массив
 * значений для каждого дня. Выделенная память возвращается вызывающей
 * функции через выходные параметры и должна освобождаться вызовом
 * free_diary. Если функция вернула код ошибки — память за ней не
 * остаётся, выходные параметры не изменяются.
 *
 * Ошибки: файл открывается только на чтение; при любой ошибке вся уже
 * выделенная память освобождается. Вызывающая функция обязана перед
 * повторной загрузкой освободить предыдущий дневник через free_diary,
 * иначе произойдёт утечка памяти.
 */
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
        const char* q;
        int only_spaces = 1;
        double* vals;
        int n, rc, i;

        /* пустые строки пропускаем */
        for (q = line; *q != '\0'; q++) {
            if (*q != ' ' && *q != '\t' && *q != '\r' && *q != '\n') {
                only_spaces = 0;
                break;
            }
        }
        if (only_spaces) continue;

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

        if (d == cap) {            /* массив дней переполнен — расширяем */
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

    if (d == 0) {                  /* в файле нет данных */
        free(m);
        free(c);
        return DIARY_ERR_EMPTY;
    }

    *measurements = m;
    *counts = c;
    *days = d;
    return DIARY_OK;
}

/*
 * free_diary — освобождает всю память дневника.
 *
 * Параметры:
 *   measurements — массив дней (может быть NULL);
 *   counts       — массив количеств измерений (может быть NULL);
 *   days         — количество дней в массиве measurements.
 *
 * Возвращаемое значение: нет.
 *
 * Память: освобождает массив значений каждого дня, сам массив
 * measurements и массив counts. После вызова переданные указатели
 * становятся недействительными; вызывающая функция должна присвоить
 * им NULL. Функция безопасна при measurements == NULL и повторном
 * вызове.
 *
 * Ошибки: единственная проверка — на NULL перед освобождением;
 * остальных ошибок быть не может.
 */
void free_diary(double** measurements, int* counts, int days)
{
    int i;

    if (measurements == NULL) return;
    for (i = 0; i < days; i++) free(measurements[i]);
    free(measurements);
    free(counts);
}

/*
 * print_diary — выводит весь дневник на экран.
 *
 * Параметры:
 *   measurements — массив дней;
 *   counts       — количества измерений по дням;
 *   days         — количество дней.
 *
 * Возвращаемое значение: нет.
 *
 * Память: не выделяет и не освобождает; данные не изменяет.
 * Ошибок нет.
 */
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

/*
 * calculate_day_average — вычисляет среднее арифметическое значений дня.
 *
 * Параметры:
 *   values — массив значений;
 *   count  — количество значений.
 *
 * Возвращаемое значение: среднее арифметическое; при count <= 0 — 0.0.
 *
 * Память: не выделяет и не освобождает; данные не изменяет.
 * Ошибок нет.
 */
double calculate_day_average(const double* values, int count)
{
    double sum = 0.0;
    int j;

    if (count <= 0) return 0.0;
    for (j = 0; j < count; j++) sum += values[j];
    return sum / count;
}

/*
 * calculate_total_average — вычисляет среднее по всем измерениям
 * всех дней.
 *
 * Параметры:
 *   measurements — массив дней;
 *   counts       — количества измерений по дням;
 *   days         — количество дней.
 *
 * Возвращаемое значение: среднее по всем измерениям;
 * если измерений нет — 0.0.
 *
 * Память: не выделяет и не освобождает; данные не изменяет.
 * Ошибок нет.
 */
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

/*
 * analyze_day — выводит статистику одного дня: количество измерений,
 * минимум, максимум и среднее.
 *
 * Параметры:
 *   measurements — массив дней;
 *   counts       — количества измерений по дням;
 *   days         — количество дней;
 *   day          — номер дня (нумерация с 1).
 *
 * Возвращаемое значение: нет; результат выводится на экран.
 *
 * Память: не выделяет и не освобождает; данные не изменяет.
 * Ошибки: при неверном номере дня или пустом дне выводится сообщение.
 */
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

/*
 * print_total_stats — выводит общую статистику по всему дневнику:
 * число измерений, глобальные минимум и максимум, среднее по всем
 * измерениям, дни с наибольшим и наименьшим средним.
 *
 * Параметры:
 *   measurements — массив дней;
 *   counts       — количества измерений по дням;
 *   days         — количество дней.
 *
 * Возвращаемое значение: нет; результат выводится на экран.
 *
 * Память: не выделяет и не освобождает; данные не изменяет.
 * Ошибки: при пустом дневнике (days == 0) выводится сообщение.
 */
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

/*
 * find_above_threshold — выводит все значения выше заданного порога
 * с указанием дня.
 *
 * Параметры:
 *   measurements — массив дней;
 *   counts       — количества измерений по дням;
 *   days         — количество дней;
 *   threshold    — порог сравнения.
 *
 * Возвращаемое значение: нет; результат выводится на экран.
 *
 * Память: не выделяет и не освобождает; данные не изменяет.
 * Ошибки: если подходящих значений нет, выводится сообщение.
 */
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

/*
 * find_max_value — выводит максимальное значение дневника и все дни,
 * в которых оно встречается.
 *
 * Параметры:
 *   measurements — массив дней;
 *   counts       — количества измерений по дням;
 *   days         — количество дней.
 *
 * Возвращаемое значение: нет; результат выводится на экран.
 *
 * Память: не выделяет и не освобождает; данные не изменяет.
 * Ошибки: при пустом дневнике (days == 0) выводится сообщение.
 */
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

/*
 * find_days_above_avg — выводит дни, среднее значение которых выше
 * заданного порога.
 *
 * Параметры:
 *   measurements — массив дней;
 *   counts       — количества измерений по дням;
 *   days         — количество дней;
 *   threshold    — порог сравнения.
 *
 * Возвращаемое значение: нет; результат выводится на экран.
 *
 * Память: не выделяет и не освобождает; данные не изменяет.
 * Ошибки: если подходящих дней нет, выводится сообщение.
 */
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

/*
 * add_measurement — добавляет новое значение в конец указанного дня.
 *
 * Параметры:
 *   measurements — массив дней;
 *   counts       — массив количеств измерений (изменяется функцией);
 *   days         — количество дней;
 *   day          — номер дня (нумерация с 1);
 *   value        — добавляемое значение.
 *
 * Возвращаемое значение:
 *    0 — значение добавлено;
 *   -1 — неверный номер дня;
 *   -2 — не хватило памяти.
 *
 * Память: расширяет массив значений выбранного дня с помощью realloc.
 * При успехе старый указатель заменяется новым, и дневник остаётся
 * согласованным. При неудаче realloc возвращает NULL и старая память
 * сохраняется — данные не теряются.
 *
 * Ошибки: неверный номер дня проверяется до изменения данных;
 * при нехватке памяти дневник остаётся в исходном состоянии.
 */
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

/*
 * remove_day — удаляет указанный день из дневника со всеми его
 * измерениями.
 *
 * Параметры:
 *   measurements — массив дней (изменяется функцией);
 *   counts       — массив количеств измерений (изменяется функцией);
 *   days         — адрес переменной с числом дней (изменяется функцией);
 *   day          — номер удаляемого дня (нумерация с 1).
 *
 * Возвращаемое значение:
 *    0 — день удалён;
 *   -1 — неверные параметры (NULL-указатели, пустой дневник
 *        или неверный номер дня).
 *
 * Память: освобождает массив значений удаляемого дня; оставшиеся дни
 * сдвигаются на его место, число дней уменьшается на единицу.
 * Запас ёмкости массивов measurements и counts не уменьшается — это
 * допустимо, повторное использование памяти произойдёт при следующей
 * загрузке файла.
 *
 * Ошибки: неверные параметры проверяются до изменения данных,
 * поэтому при ошибке дневник остаётся в исходном состоянии.
 */
int remove_day(double** measurements, int* counts, int* days, int day)
{
    int i;

    if (measurements == NULL || counts == NULL || days == NULL || *days == 0)
        return -1;
    if (day < 1 || day > *days) return -1;

    free(measurements[day - 1]);
    for (i = day - 1; i < *days - 1; i++) {
        measurements[i] = measurements[i + 1];
        counts[i] = counts[i + 1];
    }
    (*days)--;
    return 0;
}
