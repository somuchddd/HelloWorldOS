#ifndef _WIN32
#define _DEFAULT_SOURCE
#endif
#include "serial.h"
#include <stdio.h>

#ifdef _WIN32
// открытие COM-порта и настройка параметров соединения
int serial_open(serial_port_t *p, const char *name, int baud) {
    char path[256];

    // формирование пути к COM-порту
    snprintf(path, sizeof(path), "\\\\.\\%s", name);

    // открытие порта для чтения и записи
    p->handle = CreateFileA(
        path, GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, 0, NULL
    );

    if (p->handle == INVALID_HANDLE_VALUE)
        return -1;

    // получение текущих параметров порта
    DCB dcb = {0};
    dcb.DCBlength = sizeof(dcb);

    if (!GetCommState(p->handle, &dcb)) {
        serial_close(p);
        return -1;
    }

    // настройка скорости и формата передачи данных (8N1)
    dcb.BaudRate = (DWORD)baud;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;

    if (!SetCommState(p->handle, &dcb)) {
        serial_close(p);
        return -1;
    }

    // настройка таймаутов чтения
    COMMTIMEOUTS t = {0};
    t.ReadIntervalTimeout = 50;
    t.ReadTotalTimeoutConstant = 100;
    t.ReadTotalTimeoutMultiplier = 10;

    if (!SetCommTimeouts(p->handle, &t)) {
        serial_close(p);
        return -1;
    }

    // очистка входного буфера
    PurgeComm(p->handle, PURGE_RXCLEAR);

    return 0;
}


// чтение данных из COM-порта
int serial_read(serial_port_t *p, unsigned char *b, size_t n) {
    DWORD got = 0;

    if (!ReadFile(p->handle, b, (DWORD)n, &got, NULL))
        return -1;

    return (int)got;
}


// запись данных в COM-порт
int serial_write(serial_port_t *p, const unsigned char *b, size_t n) {
    DWORD sent = 0;

    if (!WriteFile(p->handle, b, (DWORD)n, &sent, NULL))
        return -1;

    return (int)sent;
}


// закрытие COM-порта
void serial_close(serial_port_t *p) {
    if (p->handle != INVALID_HANDLE_VALUE) {
        CloseHandle(p->handle);
        p->handle = INVALID_HANDLE_VALUE;
    }
}

#else
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <errno.h>

// преобразование скорости передачи в системную константу
static speed_t baud_const(int baud) {
    switch (baud) {
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
        default: return 0;
    }
}


// открытие последовательного порта и настройка параметров
int serial_open(serial_port_t *p, const char *name, int baud) {
    speed_t speed = baud_const(baud);

    if (!speed)
        return -1;

    // открытие устройства для чтения и записи
    p->fd = open(name, O_RDWR | O_NOCTTY | O_NONBLOCK);

    if (p->fd < 0)
        return -1;

    // получение текущих параметров терминала
    struct termios tty;

    if (tcgetattr(p->fd, &tty) < 0) {
        serial_close(p);
        return -1;
    }

    // отключение обработки входных и выходных данных
    cfmakeraw(&tty);

    // установка скорости передачи
    cfsetispeed(&tty, speed);
    cfsetospeed(&tty, speed);

    // настройка формата передачи данных (8N1)
    tty.c_cflag |= CLOCAL | CREAD;
    tty.c_cflag &= ~(PARENB | CSTOPB | CSIZE);
    tty.c_cflag |= CS8;

    // применение настроек
    if (tcsetattr(p->fd, TCSANOW, &tty) < 0) {
        serial_close(p);
        return -1;
    }

    // очистка входного буфера
    tcflush(p->fd, TCIFLUSH);

    return 0;
}


// чтение данных из последовательного порта
int serial_read(serial_port_t *p, unsigned char *b, size_t n) {
    int r = (int)read(p->fd, b, n);

    // отсутствие данных или прерывание операции
    if (r < 0 && (errno == EAGAIN || errno == EINTR))
        return 0;

    return r;
}


// запись данных в последовательный порт
int serial_write(serial_port_t *p, const unsigned char *b, size_t n) {
    int r = (int)write(p->fd, b, n);

    // порт временно не готов к записи
    if (r < 0 && (errno == EAGAIN || errno == EINTR))
        return 0;

    return r;
}


// закрытие последовательного порта
void serial_close(serial_port_t *p) {
    if (p->fd >= 0) {
        close(p->fd);
        p->fd = -1;
    }
}

#endif
