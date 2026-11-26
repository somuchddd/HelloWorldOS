#include <stdio.h>
#include <stdint.h>
#include <string.h>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <unistd.h>
#endif

#include "logger.h"
#include "timer.h"
#include "counter.h"
#include "shared_memory.h"
#include "process_library.h"

int main(int argc, char* argv[])
{
    counter_init();

    int pid;

#ifdef _WIN32
    pid = (int)GetCurrentProcessId();
#else
    pid = (int)getpid();
#endif

    // ребенок 1
    if (argc > 1 && strcmp(argv[1], "--child1") == 0) {
        FILE* log = logger_open("program.log");

        if (log == NULL)
            return 1;

        logger_write_start(log, pid);
        shared_counter_add(10);
        logger_write_exit(log, pid);

        fclose(log);
        return 0;
    }

    // ребенок 2
    if (argc > 1 && strcmp(argv[1], "--child2") == 0) {
        FILE* log = logger_open("program.log");

        if (log == NULL)
            return 1;

        logger_write_start(log, pid);
        shared_counter_multiply(2);
        timer_sleep(2000);
        shared_counter_divide(2);
        logger_write_exit(log, pid);

        fclose(log);
        return 0;
    }

    // выбор босса
    int is_leader = shared_memory_try_become_leader();
    FILE* log = NULL;

    if (is_leader) {
        log = logger_open("program.log");

        if (log == NULL) {
            shared_memory_release_leader();
            return 1;
        }

        logger_write_start(log, pid);
    }

    counter_start_input();

    uint64_t now = timer_get_ms();
    uint64_t next_increment = now + 300;
    uint64_t next_log = now + 1000;
    uint64_t next_child = now + 3000;

#ifdef _WIN32
    char executable[MAX_PATH];
    GetModuleFileNameA(NULL, executable, MAX_PATH);
#else
    const char* executable = argv[0];
#endif
    // инициализация детей
    Process child1 = {0};
    Process child2 = {0};

    const char* child1_args[] = {"--child1"};
    const char* child2_args[] = {"--child2"};

    while (1) {

        // попытка стать боссом
        if (!is_leader && shared_memory_try_become_leader()) {
            log = logger_open("program.log");

            if (log != NULL) {
                is_leader = 1;
                logger_write_start(log, pid);

                now = timer_get_ms();
                next_log = now + 1000;
                next_child = now + 3000;
            }
            else {
                shared_memory_release_leader();
            }
        }

        now = timer_get_ms();

        uint64_t next_event = next_increment;

        if (is_leader) {
            if (next_log < next_event)
                next_event = next_log;

            if (next_child < next_event)
                next_event = next_child;
        }

        if (now < next_event)
            timer_sleep((int)(next_event - now));

        now = timer_get_ms();

        // увеличение счетчика
        while (now >= next_increment) {
            shared_counter_add(1);
            next_increment += 300;
        }

        if (!is_leader)
            continue;

        // счетчик в лог
        while (now >= next_log) {
            logger_write_counter(log, pid, shared_counter_get());
            next_log += 1000;
        }

        // запуск детей
        while (now >= next_child) {

            // первый ребенок
            if (!process_is_running(&child1)) {
                if (!process_start(
                    &child1, executable, child1_args, 1
                )) {
                    fprintf(log, "[ERROR] Failed to start child1\n");
                    fflush(log);
                }
            }
            else {
                fprintf(log, "[SKIP] Child1 is still running\n");
                fflush(log);
            }

            // второй дочерний процесс
            if (!process_is_running(&child2)) {
                if (!process_start(
                    &child2, executable, child2_args, 1
                )) {
                    fprintf(log, "[ERROR] Failed to start child2\n");
                    fflush(log);
                }
            }
            else {
                fprintf(log, "[SKIP] Child2 is still running\n");
                fflush(log);
            }

            next_child += 3000;
        }
    }

    return 0;
}
