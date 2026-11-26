#ifndef _WIN32
#define _POSIX_C_SOURCE 199309L
#endif

#include "logger.h"

#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/time.h>
#endif

FILE* logger_open(const char* filename)
{
    return fopen(filename, "a");
}

static void get_current_time(char* buffer, size_t size)
{
    struct tm time_info;
    int milliseconds;

#ifdef _WIN32
    SYSTEMTIME st;
    GetLocalTime(&st);

    time_info.tm_year = st.wYear - 1900;
    time_info.tm_mon = st.wMonth - 1;
    time_info.tm_mday = st.wDay;
    time_info.tm_hour = st.wHour;
    time_info.tm_min = st.wMinute;
    time_info.tm_sec = st.wSecond;

    milliseconds = st.wMilliseconds;

#else
    struct timeval tv;
    gettimeofday(&tv, NULL);

    time_t seconds = tv.tv_sec;

    localtime_r(&seconds, &time_info);

    milliseconds = tv.tv_usec / 1000;
#endif

    snprintf(buffer, size,
        "%04d-%02d-%02d %02d:%02d:%02d.%03d",
        time_info.tm_year + 1900,
        time_info.tm_mon + 1,
        time_info.tm_mday,
        time_info.tm_hour,
        time_info.tm_min,
        time_info.tm_sec,
        milliseconds);
}

void logger_write_start(FILE* log, int pid)
{
    char time_string[64];

    get_current_time(time_string, sizeof(time_string));

    fprintf(log, "[START] PID: %d | Time: %s\n",
            pid, time_string);

    fflush(log);
}

void logger_write_counter(FILE* log, int pid, int counter)
{
    char time_string[64];

    get_current_time(time_string, sizeof(time_string));

    fprintf(log, "[COUNTER] PID: %d | Time: %s | Counter: %d\n",
            pid, time_string, counter);

    fflush(log);
}

void logger_write_exit(FILE* log, int pid)
{
    char time_string[64];

    get_current_time(time_string, sizeof(time_string));

    fprintf(log, "[EXIT] PID: %d | Time: %s\n",
            pid, time_string);

    fflush(log);
}