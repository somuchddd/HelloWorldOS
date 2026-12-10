#include "serial.h"
#include "logger.h"

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

// флаг продолжения работы программы
static volatile sig_atomic_t running = 1;


// обработчик сигнала завершения программы
static void stop(int s) {
    (void)s;
    running = 0;
}


// задержка выполнения программы
static void sleep_ms(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}


int main(int argc, char **argv) {
    // проверка наличия имени последовательного порта
    if (argc < 2) {
        printf("Usage: monitor COM4\n");
        return 1;
    }

    // регистрация обработчика сигнала ctrl+c
    signal(SIGINT, stop);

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

    // открытие файлов логирования
    if (logger_open() != 0) {
        printf("Cannot open logs\n");
        serial_close(&port);
        return 1;
    }

    // буферы для чтения данных и формирования строки
    char buffer[128];
    char line[128];
    int pos = 0;

    printf("Monitor started\n");

    // основной цикл чтения данных
    while (running) {
        int n = serial_read(&port, (unsigned char *)buffer,
                            sizeof(buffer));

        if (n < 0) break;

        // ожидание данных при пустом буфере
        if (n == 0) {
            sleep_ms(10);
            continue;
        }

        // обработка полученных символов
        for (int i = 0; i < n; i++) {
            char c = buffer[i];

            // игнорирование символа возврата каретки
            if (c == '\r') continue;

            // накопление символов до конца строки
            if (c != '\n') {
                if (pos < 127)
                    line[pos++] = c;
                else
                    pos = 0;

                continue;
            }

            if (pos == 0) continue;

            // завершение строки и преобразование температуры в число
            line[pos] = '\0';
            pos = 0;

            char *end;
            double temp = strtod(line, &end);

            // проверка корректности полученного значения
            if (end == line || *end != '\0')
                continue;

            // запись измерения в лог и вывод на экран
            logger_add(temp);
            printf("Temperature: %.2f C\n", temp);
        }
    }

    // закрытие порта и файлов логирования
    serial_close(&port);
    logger_close();

    printf("Monitor stopped\n");

    return 0;
}
