#ifndef PROCESS_H
#define PROCESS_H

#ifdef _WIN32
    #include <windows.h>
#else
    #include <sys/types.h>
#endif

typedef struct {
#ifdef _WIN32
    PROCESS_INFORMATION info;
#else
    pid_t pid;
#endif
} Process;

int process_start(
    Process* process,
    const char* program,
    const char* args[],
    int arg_count
);

int process_wait(Process* process, int* exit_code);

int process_is_running(Process* process);
#endif