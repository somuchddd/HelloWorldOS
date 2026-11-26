#include "process_library.h"

#include <stdio.h>
#include <stdlib.h>

#ifndef _WIN32
    #include <unistd.h>
    #include <sys/wait.h>
#else
    #include <string.h>
#endif

int process_start(
    Process* process,
    const char* program,
    const char* args[],
    int arg_count
)
{
#ifdef _WIN32

    STARTUPINFOA startup = {0};
    startup.cb = sizeof(startup);

    char command[4096];

    int position = snprintf(
        command, sizeof(command), "\"%s\"", program
    );

    if (position < 0 || position >= sizeof(command))
        return 0;

    for (int i = 0; i < arg_count; i++) {
        int written = snprintf(
            command + position,
            sizeof(command) - position,
            " \"%s\"",
            args[i]
        );

        if (written < 0 || written >= sizeof(command) - position)
            return 0;

        position += written;
    }

    return CreateProcessA(
        NULL,
        command,
        NULL,
        NULL,
        FALSE,
        0,
        NULL,
        NULL,
        &startup,
        &process->info
    );

#else

    pid_t pid = fork();

    if (pid < 0)
        return 0;

    if (pid == 0) {
        char** argv = malloc((arg_count + 2) * sizeof(char*));

        if (argv == NULL)
            _exit(127);

        argv[0] = (char*)program;

        for (int i = 0; i < arg_count; i++)
            argv[i + 1] = (char*)args[i];

        argv[arg_count + 1] = NULL;

        execvp(program, argv);
        _exit(127);
    }

    process->pid = pid;

    return 1;

#endif
}

int process_wait(Process* process, int* exit_code)
{
#ifdef _WIN32

    if (WaitForSingleObject(
        process->info.hProcess, INFINITE
    ) != WAIT_OBJECT_0)
        return 0;

    DWORD code;

    if (!GetExitCodeProcess(process->info.hProcess, &code))
        return 0;

    *exit_code = (int)code;

    CloseHandle(process->info.hProcess);
    CloseHandle(process->info.hThread);

    process->info.hProcess = NULL;
    process->info.hThread = NULL;

    return 1;

#else

    int status;

    if (waitpid(process->pid, &status, 0) == -1)
        return 0;

    if (WIFEXITED(status))
        *exit_code = WEXITSTATUS(status);
    else
        *exit_code = -1;

    process->pid = -1;

    return 1;

#endif
}

int process_is_running(Process* process)
{
#ifdef _WIN32

    if (process->info.hProcess == NULL)
        return 0;

    DWORD result = WaitForSingleObject(
        process->info.hProcess, 0
    );

    if (result == WAIT_TIMEOUT)
        return 1;

    if (result == WAIT_OBJECT_0) {
        CloseHandle(process->info.hProcess);
        CloseHandle(process->info.hThread);

        process->info.hProcess = NULL;
        process->info.hThread = NULL;
    }

    return 0;

#else

    if (process->pid <= 0)
        return 0;

    int result = waitpid(process->pid, NULL, WNOHANG);

    if (result == 0)
        return 1;

    if (result == process->pid) {
        process->pid = -1;
        return 0;
    }

    return 0;

#endif
}