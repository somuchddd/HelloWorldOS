
#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

uint64_t timer_get_ms(void);

void timer_sleep(int milliseconds);

#endif
