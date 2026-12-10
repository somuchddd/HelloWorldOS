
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

#define TEST_MODE 1
#define TEST_HOUR 30
#define TEST_DAY 120

#define DAY 60
#define MONTH 120

static FILE *measurements;
static FILE *hourly;
static FILE *daily;

static time_t current_hour = 0;
static time_t current_day = 0;
static time_t last_cleanup = 0;

static double hour_sum = 0;
static double day_sum = 0;

static int hour_count = 0;
static int day_count = 0;

static time_t get_time(void) {
#if TEST_MODE
    static time_t start = 0;

    if (start == 0)
        start = time(NULL);

    return time(NULL);
#else
    return time(NULL);
#endif
}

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

/* Удаление старых записей из CSV */

static void cleanup_file(const char *path, time_t cutoff,
                         int current_year_only) {
    char temp[256];
    snprintf(temp, sizeof(temp), "%s.tmp", path);

    FILE *in = fopen(path, "r");
    if (!in) return;

    FILE *out = fopen(temp, "w");
    if (!out) {
        fclose(in);
        return;
    }

    char line[256];

    /* Сохраняем заголовок */
    if (fgets(line, sizeof(line), in))
        fputs(line, out);

    time_t now = time(NULL);

    struct tm now_tm = *localtime(&now);

    while (fgets(line, sizeof(line), in)) {
        char *end;
        long long timestamp = strtoll(line, &end, 10);

        if (end == line || *end != ',')
            continue;

        int keep = timestamp >= cutoff;

        if (current_year_only) {
            time_t t = (time_t)timestamp;
            struct tm record_tm = *localtime(&t);

            keep = record_tm.tm_year == now_tm.tm_year;
        }

        if (keep)
            fputs(line, out);
    }

    fclose(in);
    fclose(out);

#ifdef _WIN32
    if (!MoveFileExA(temp, path, MOVEFILE_REPLACE_EXISTING))
        remove(temp);
#else
    if (rename(temp, path) != 0)
        remove(temp);
#endif
}

static void cleanup(void) {
    time_t now = time(NULL);

    cleanup_file("logs/measurements.csv", now - DAY, 0);
    cleanup_file("logs/hourly.csv", now - MONTH, 0);
    cleanup_file("logs/daily.csv", now, 1);

    last_cleanup = now;
}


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

    if (!measurements || !hourly || !daily) {
        logger_close();
        return -1;
    }

    if (ftell(measurements) == 0)
        fprintf(measurements,
                "epoch_seconds,datetime,temperature\n");

    if (ftell(hourly) == 0)
        fprintf(hourly,
                "epoch_seconds,datetime,average_temperature,samples\n");

    if (ftell(daily) == 0)
        fprintf(daily,
                "epoch_seconds,date,average_temperature,samples\n");

    fflush(measurements);
    fflush(hourly);
    fflush(daily);

    return 0;
}


void logger_add(double temperature) {
    time_t now = get_time();

    time_t new_hour = period_start(now, 0);
    time_t new_day = period_start(now, 1);

    struct tm *tm = localtime(&now);
    char date[32];

    strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", tm);

    if (current_hour == 0)
        current_hour = new_hour;

    if (current_day == 0)
        current_day = new_day;

    if (new_hour != current_hour) {
        if (hour_count)
            fprintf(hourly, "%lld,%s,%.2f,%d\n",
                (long long)current_hour, date,
                hour_sum / hour_count, hour_count);

        current_hour = new_hour;
        hour_sum = 0;
        hour_count = 0;
    }

    if (new_day != current_day) {
        if (day_count)
            fprintf(daily, "%lld,%s,%.2f,%d\n",
                (long long)current_day, date,
                day_sum / day_count, day_count);

        current_day = new_day;
        day_sum = 0;
        day_count = 0;
    }

    fprintf(measurements, "%lld,%s,%.2f\n",
            (long long)now, date, temperature);

    fflush(measurements);

    hour_sum += temperature;
    day_sum += temperature;

    hour_count++;
    day_count++;

    if (now - last_cleanup >= 60) {
        fflush(measurements);
        fflush(hourly);
        fflush(daily);

        fclose(measurements);
        fclose(hourly);
        fclose(daily);

        cleanup();

        measurements = fopen("logs/measurements.csv", "a");
        hourly = fopen("logs/hourly.csv", "a");
        daily = fopen("logs/daily.csv", "a");
    }

    if (!measurements || !hourly || !daily) {
        fprintf(stderr, "Cannot reopen log files\n");
    }
}

void logger_close(void) {
    if (measurements) {
        fclose(measurements);
        measurements = NULL;
    }

    if (hourly) {
        fclose(hourly);
        hourly = NULL;
    }

    if (daily) {
        fclose(daily);
        daily = NULL;
    }
}
