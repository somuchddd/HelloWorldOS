#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#else
#include <sys/stat.h>
#endif

// Параметры тестового режима
#define TEST_MODE 1
#define TEST_HOUR 30
#define TEST_DAY 120
// Время хранения записей в секундах
#define DAY 60
#define MONTH 120

// Файлы для записи измерений и средних значений
static FILE *measurements, *hourly, *daily;
// Начало текущего периода и время последней очистки
static time_t current_hour = 0;
static time_t current_day = 0;
static time_t last_cleanup = 0;
// Суммы температур и количество измерений
static double hour_sum = 0, day_sum = 0;
static int hour_count = 0, day_count = 0;


// Определение начала текущего часа или дня
static time_t period_start(time_t t, int daily_period) {
#if TEST_MODE
    int period = daily_period ? TEST_DAY : TEST_HOUR;
    return (t / period) * period;
#else
    struct tm tm = *localtime(&t);
    tm.tm_min = 0;
    tm.tm_sec = 0;

    if (daily_period)
        tm.tm_hour = 0;

    return mktime(&tm);
#endif
}

// Удаление старых записей из CSV-файла
static void cleanup_file(const char *path, time_t cutoff, int year_only) {
    char temp[256], line[256];

    // Создание временного файла
    snprintf(temp, sizeof(temp), "%s.tmp", path);

    FILE *in = fopen(path, "r");
    if (!in) return;

    FILE *out = fopen(temp, "w");
    if (!out) {
        fclose(in);
        return;
    }

    // Сохранение заголовка CSV
    if (fgets(line, sizeof(line), in))
        fputs(line, out);

    // Получение текущего года
    struct tm now_tm = *localtime(&(time_t){time(NULL)});

    // Чтение и фильтрация записей
    while (fgets(line, sizeof(line), in)) {
        char *end;
        time_t t = (time_t)strtoll(line, &end, 10);

        // Пропуск некорректных строк
        if (end == line || *end != ',')
            continue;

        int keep = t >= cutoff;

        // При необходимости оставляем только записи текущего года
        if (year_only) {
            struct tm record_tm = *localtime(&t);
            keep = record_tm.tm_year == now_tm.tm_year;
        }

        if (keep)
            fputs(line, out);
    }

    fclose(in);
    fclose(out);

    // Замена исходного файла временным
#ifdef _WIN32
    if (!MoveFileExA(temp, path, MOVEFILE_REPLACE_EXISTING))
        remove(temp);
#else
    if (rename(temp, path))
        remove(temp);
#endif
}


// Очистка всех CSV-файлов от старых записей
static void cleanup(void) {
    time_t now = time(NULL);

    cleanup_file("logs/measurements.csv", now - DAY, 0);
    cleanup_file("logs/hourly.csv", now - MONTH, 0);
    cleanup_file("logs/daily.csv", now, 1);

    last_cleanup = now;
}


// Создание директории и открытие файлов логирования
int logger_open(void) {
#ifdef _WIN32
    _mkdir("logs");
#else
    mkdir("logs", 0755);
#endif

    cleanup();

    measurements = fopen("logs/measurements.csv", "a");
    hourly = fopen("logs/hourly.csv", "a");
    daily = fopen("logs/daily.csv", "a");

    // Проверка успешного открытия файлов
    if (!measurements || !hourly || !daily) {
        logger_close();
        return -1;
    }

    // Запись заголовков в пустые файлы
    if (ftell(measurements) == 0)
        fprintf(measurements, "epoch_seconds,datetime,temperature\n");

    if (ftell(hourly) == 0)
        fprintf(hourly, "epoch_seconds,datetime,average_temperature,samples\n");

    if (ftell(daily) == 0)
        fprintf(daily, "epoch_seconds,date,average_temperature,samples\n");

    return 0;
}


// Запись нового измерения и обновление средних значений
void logger_add(double temperature) {
    time_t now = time(NULL);

    // Определение начала текущих периодов
    time_t h = period_start(now, 0);
    time_t d = period_start(now, 1);

    // Форматирование текущей даты и времени
    char date[32];
    strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", localtime(&now));

    // Инициализация периодов при первом измерении
    if (!current_hour) current_hour = h;
    if (!current_day) current_day = d;

    // Завершение предыдущего часового периода
    if (h != current_hour) {
        if (hour_count)
            fprintf(hourly, "%lld,%s,%.2f,%d\n",
                (long long)current_hour, date,
                hour_sum / hour_count, hour_count);

        current_hour = h;
        hour_sum = 0;
        hour_count = 0;
    }

    // Завершение предыдущего дневного периода
    if (d != current_day) {
        if (day_count)
            fprintf(daily, "%lld,%s,%.2f,%d\n",
                (long long)current_day, date,
                day_sum / day_count, day_count);

        current_day = d;
        day_sum = 0;
        day_count = 0;
    }

    // Запись отдельного измерения
    fprintf(measurements, "%lld,%s,%.2f\n",
        (long long)now, date, temperature);

    fflush(measurements);

    // Обновление накопленных сумм и количества измерений
    hour_sum += temperature;
    day_sum += temperature;
    hour_count++;
    day_count++;

    // Очистка файлов раз в 60 секунд
    if (now - last_cleanup >= 60) {
        fflush(measurements);
        fflush(hourly);
        fflush(daily);

        fclose(measurements);
        fclose(hourly);
        fclose(daily);

        cleanup();

        // Повторное открытие файлов после очистки
        measurements = fopen("logs/measurements.csv", "a");
        hourly = fopen("logs/hourly.csv", "a");
        daily = fopen("logs/daily.csv", "a");
    }
}


// Закрытие файлов логирования
void logger_close(void) {
    if (measurements) fclose(measurements);
    if (hourly) fclose(hourly);
    if (daily) fclose(daily);

    measurements = hourly = daily = NULL;
}
