#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
    #include <windows.h>
    #include <process.h>
#else
    #include <pthread.h>
#endif

#include "counter.h"
#include "shared_memory.h"

#ifdef _WIN32
unsigned __stdcall input_thread(void* arg)
#else
void* input_thread(void* arg)
#endif
{
    int value;

    while (scanf("%d", &value) == 1) {
        shared_counter_set(value);
        printf("Counter changed to %d\n", value);
    }

    return 0;
}

void counter_init(void)
{
    if (!shared_memory_init()) {
        fprintf(stderr, "Failed to initialize shared memory\n");
        exit(1);
    }
}

void counter_start_input(void)
{
#ifdef _WIN32
    uintptr_t thread = _beginthreadex(NULL, 0, input_thread, NULL, 0, NULL);

    if (thread)
        CloseHandle((HANDLE)thread);
#else
    pthread_t thread;

    if (pthread_create(&thread, NULL, input_thread, NULL) == 0)
        pthread_detach(thread);
#endif
}