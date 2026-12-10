#ifndef LOGGER_H
#define LOGGER_H

int logger_open(void);
void logger_add(double temperature);
void logger_close(void);

#endif
