
#ifndef _WIN32
#define _POSIX_C_SOURCE 199309L
#endif

#include "timer.h"

#ifdef _WIN32

#include <windows.h>

uint64_t timer_get_ms(void)
{
    return GetTickCount64();
}

void timer_sleep(int milliseconds)
{
    Sleep(milliseconds);
}

#else

#include <time.h>

uint64_t timer_get_ms(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (uint64_t)ts.tv_sec * 1000
         + (uint64_t)ts.tv_nsec / 1000000;
}

void timer_sleep(int milliseconds)
{
    struct timespec ts;

    ts.tv_sec = milliseconds / 1000;
    ts.tv_nsec = (milliseconds % 1000) * 1000000L;

    nanosleep(&ts, NULL);
}

#endif