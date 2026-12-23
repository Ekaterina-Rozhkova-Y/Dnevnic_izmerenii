#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include "diary.h"

/*
 * main — точка входа программы «Дневник измерений».
 *
 * Параметры: нет (void).
 *
 * Возвращаемое значение: 0 — нормальное завершение программы.
 *
 * Память: владеет дневником (measurements, counts); освобождает его
 * через free_diary при завершении работы и перед каждой повторной
 * загрузкой файла. После освобождения указатели обнуляются, чтобы
 * исключить обращение к освобождённой памяти.
 *
 * Ошибки: некорректный ввод в меню (scanf не смог прочитать число)
 * приводит к завершению программы; ошибки загрузки файла обрабатываются
 * по кодам возврата с выводом поясняющих сообщений, неверные номера
 * дней проверяются внутри функций дневника.
 */
int main(void)
{
    double** measurements = NULL;
    int* counts = NULL;
    int days = 0;
    int choice, d1;
    char fname[256];
    double value, threshold;

    setlocale(LC_ALL, "Russian");
    setlocale(LC_NUMERIC, "C"); /* десятичный разделитель чисел — точка */

    do {
        printf("\n===== ДНЕВНИК ИЗМЕРЕНИЙ =====\n");
        printf("1. Загрузить данные из файла\n");
        printf("2. Показать весь дневник\n");
        printf("3. Проанализировать отдельный день\n");
        printf("4. Показать общую статистику\n");
        printf("5. Найти измерения по условию\n");
        printf("6. Добавить измерение в день\n");
        printf("7. Удалить день\n");
        printf("0. Завершить работу\n");
        printf("Ваш выбор: ");

        if (scanf("%d", &choice) != 1) break;

        if (choice >= 2 && choice <= 7 && days == 0) {
            printf("Сначала загрузите дневник из файла (пункт 1)\n");
            continue;
        }

        switch (choice) {
        case 1:
            printf("Имя файла: ");
            if (scanf("%255s", fname) != 1) break;

            if (days > 0) {
                free_diary(measurements, counts, days);
                measurements = NULL;
                counts = NULL;
                days = 0;
            }

            {
                int rc = load_measurements(fname, &measurements, &counts, &days);
                if (rc == DIARY_OK)
                    printf("Загружено дней: %d\n", days);
                else if (rc == DIARY_ERR_OPEN)
                    printf("Файл '%s' не найден. Проверьте имя и папку\n", fname);
                else if (rc == DIARY_ERR_EMPTY)
                    printf("Файл пуст или не читается\n");
                else
                    printf("Не удалось загрузить данные (код %d)\n", rc);
            }
            break;

        case 2:
            print_diary(measurements, counts, days);
            break;

        case 3:
            printf("Номер дня (1..%d): ", days);
            if (scanf("%d", &d1) == 1)
                analyze_day(measurements, counts, days, d1);
            break;

        case 4:
            print_total_stats(measurements, counts, days);
            break;

        case 5:
            printf("1 — значения выше порога\n");
            printf("2 — день с максимальным значением\n");
            printf("3 — дни со средним выше порога\n");
            printf("Ваш выбор: ");
            if (scanf("%d", &d1) != 1) break;
            if (d1 == 1) {
                printf("Порог: ");
                if (scanf("%lf", &threshold) == 1)
                    find_above_threshold(measurements, counts, days, threshold);
            }
            else if (d1 == 2) {
                find_max_value(measurements, counts, days);
            }
            else if (d1 == 3) {
                printf("Порог: ");
                if (scanf("%lf", &threshold) == 1)
                    find_days_above_avg(measurements, counts, days, threshold);
            }
            break;

        case 6:
            printf("Номер дня (1..%d): ", days);
            if (scanf("%d", &d1) != 1) break;
            printf("Новое значение: ");
            if (scanf("%lf", &value) == 1) {
                if (add_measurement(measurements, counts, days, d1, value) == 0)
                    printf("Добавлено в день %d\n", d1);
                else
                    printf("Ошибка добавления\n");
            }
            break;

        case 7:
            printf("Номер дня (1..%d): ", days);
            if (scanf("%d", &d1) == 1) {
                if (remove_day(measurements, counts, &days, d1) == 0)
                    printf("День %d удалён. Осталось дней: %d\n", d1, days);
                else
                    printf("Ошибка удаления: нет такого дня\n");
            }
            break;

        case 0:
            printf("Выход\n");
            break;

        default:
            printf("Нет такого пункта\n");
        }
    } while (choice != 0);

    free_diary(measurements, counts, days);
    return 0;
}
