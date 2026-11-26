
#ifndef SHARED_MEMORY_H
#define SHARED_MEMORY_H

int shared_memory_init(void);
void shared_memory_close(void);

int shared_memory_try_become_leader(void);
void shared_memory_release_leader(void);

int shared_counter_get(void);
void shared_counter_set(int value);
void shared_counter_add(int value);
void shared_counter_multiply(int value);
void shared_counter_divide(int value);

#endif
