#ifndef SERIAL_H
#define SERIAL_H

#include <stddef.h>

#ifdef _WIN32
#include <windows.h>
typedef struct {
    HANDLE handle;
} serial_port_t;
#else
typedef struct {
    int fd;
} serial_port_t;
#endif

int serial_open(serial_port_t *p, const char *name, int baud);
int serial_read(serial_port_t *p, unsigned char *b, size_t n);
int serial_write(serial_port_t *p, const unsigned char *b, size_t n);
void serial_close(serial_port_t *p);

#endif
