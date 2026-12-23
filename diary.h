#ifndef DIARY_H
#define DIARY_H

/* Коды возврата функции загрузки */
#define DIARY_OK        0   /* успех */
#define DIARY_ERR_OPEN  -1  /* файл не открылся */
#define DIARY_ERR_DATA  -2  /* некорректная строка в файле */
#define DIARY_ERR_MEM   -3  /* ошибка выделения памяти */
#define DIARY_ERR_EMPTY -4  /* в файле нет данных */

#define LINE_MAX_LEN 4096   /* максимальная длина строки файла */

/* --- Загрузка и освобождение --- */

/*
 * load_measurements — загружает дневник из текстового файла.
 * Подробное описание — перед реализацией в diary.c.
 */
int load_measurements(const char* filename,
    double*** measurements, int** counts, int* days);

/*
 * free_diary — освобождает всю память дневника.
 * Подробное описание — перед реализацией в diary.c.
 */
void free_diary(double** measurements, int* counts, int days);

/* --- Просмотр и анализ --- */
void print_diary(double** measurements, const int* counts, int days);
void analyze_day(double** measurements, const int* counts, int days, int day);
void print_total_stats(double** measurements, const int* counts, int days);

/* --- Поиск по условию --- */
void find_above_threshold(double** measurements, const int* counts,
    int days, double threshold);
void find_max_value(double** measurements, const int* counts, int days);
void find_days_above_avg(double** measurements, const int* counts,
    int days, double threshold);

/* --- Средние значения --- */
double calculate_day_average(const double* values, int count);
double calculate_total_average(double** measurements, const int* counts, int days);

/* --- Дополнительная возможность 5.2 --- */

/*
 * add_measurement — добавляет значение в конец указанного дня.
 * Подробное описание — перед реализацией в diary.c.
 */
int add_measurement(double** measurements, int* counts,
    int days, int day, double value);

/*
 * remove_day — удаляет указанный день из дневника.
 * Подробное описание — перед реализацией в diary.c.
 */
int remove_day(double** measurements, int* counts, int* days, int day);

#endif
