#include "serial.h"

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <time.h>
#include <math.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <errno.h>
#endif

// флаг продолжения работы программы
static volatile sig_atomic_t running = 1;


// обработчик сигнала завершения программы
static void stop(int s) {
    (void)s;
    running = 0;
}


// задержка выполнения программы на заданное время
static void pause_seconds(double sec) {
#ifdef _WIN32
    Sleep((DWORD)(sec * 1000));
#else
    struct timespec ts = {
        (time_t)sec,
        (long)((sec - (time_t)sec) * 1e9)
    };
    nanosleep(&ts, NULL);
#endif
}


int main(int argc, char **argv) {
    // проверка наличия имени последовательного порта
    if (argc < 2) {
        printf("Usage: simulator COM3\n");
        return 1;
    }

    // интервал между отправками измерений
    double interval = 2.0;

    serial_port_t port;

    // инициализация дескриптора порта
#ifdef _WIN32
    port.handle = INVALID_HANDLE_VALUE;
#else
    port.fd = -1;
#endif

    // открытие последовательного порта
    if (serial_open(&port, argv[1], 9600) != 0) {
        printf("Cannot open port\n");
        return 1;
    }

    // регистрация обработчика ctrl+c и инициализация генератора случайных чисел
    signal(SIGINT, stop);
    srand((unsigned)time(NULL));

    double base = 22.0;
    unsigned long i = 0;

    // генерация и отправка значений температуры
    while (running) {
        double temp = base
            + 3.0 * sin((double)i / 180.0)
            + ((rand() % 101) - 50) / 100.0;

        char msg[64];
        int len = snprintf(msg, sizeof(msg), "%.2f\n", temp);

        int sent = 0;

        // отправка строки с учётом возможной частичной записи
        while (sent < len && running) {
            int n = serial_write(
                &port,
                (unsigned char *)msg + sent,
                (size_t)(len - sent)
            );

            if (n < 0) {
                running = 0;
                break;
            }

            sent += n;

            if (n == 0)
                pause_seconds(0.01);
        }

        // вывод отправленного значения в консоль
        printf("%.2f C\n", temp);
        fflush(stdout);

        i++;
        pause_seconds(interval);
    }

    // закрытие последовательного порта
    serial_close(&port);

    return 0;
}
