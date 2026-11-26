#ifndef LOGGER_H
#define LOGGER_H

#include <stdio.h>

FILE* logger_open(const char* filename);

void logger_write_start(FILE* log, int pid);

void logger_write_counter(FILE* log, int pid, int counter);

void logger_write_exit(FILE* log, int pid);

#endif
