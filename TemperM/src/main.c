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

static volatile sig_atomic_t running = 1;

static void stop(int s) {
    (void)s;
    running = 0;
}

static void sleep_ms(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("Usage: monitor COM4\n");
        return 1;
    }

    signal(SIGINT, stop);

    serial_port_t port;

#ifdef _WIN32
    port.handle = INVALID_HANDLE_VALUE;
#else
    port.fd = -1;
#endif

    if (serial_open(&port, argv[1], 9600) != 0) {
        printf("Cannot open port\n");
        return 1;
    }

    if (logger_open() != 0) {
        printf("Cannot open logs\n");
        serial_close(&port);
        return 1;
    }

    char buffer[128];
    char line[128];
    int pos = 0;

    printf("Monitor started\n");

    while (running) {
        int n = serial_read(&port, (unsigned char *)buffer,
                            sizeof(buffer));

        if (n < 0) break;

        if (n == 0) {
            sleep_ms(10);
            continue;
        }

        for (int i = 0; i < n; i++) {
            char c = buffer[i];

            if (c == '\r') continue;

            if (c != '\n') {
                if (pos < 127)
                    line[pos++] = c;
                else
                    pos = 0;

                continue;
            }

            if (pos == 0) continue;

            line[pos] = '\0';
            pos = 0;

            char *end;
            double temp = strtod(line, &end);

            if (end == line || *end != '\0')
                continue;

            logger_add(temp);
            printf("Temperature: %.2f C\n", temp);
        }
    }

    serial_close(&port);
    logger_close();

    printf("Monitor stopped\n");

    return 0;
}
