
#include "shared_memory.h"

#ifdef _WIN32

#include <windows.h>

static HANDLE mapping = NULL;
static HANDLE mutex = NULL;
static HANDLE leader_mutex = NULL;

static int* shared_counter = NULL;
static int leader_owned = 0;

int shared_memory_init(void)
{
    mutex = CreateMutexA(NULL, FALSE, "Local\\ProcessCounterMutex");

    if (mutex == NULL)
        return 0;

    WaitForSingleObject(mutex, INFINITE);

    mapping = CreateFileMappingA(
        INVALID_HANDLE_VALUE,
        NULL,
        PAGE_READWRITE,
        0,
        sizeof(int),
        "Local\\ProcessCounterMemory"
    );

    if (mapping == NULL) {
        ReleaseMutex(mutex);
        return 0;
    }

    int is_new = GetLastError() != ERROR_ALREADY_EXISTS;

    shared_counter = (int*)MapViewOfFile(
        mapping,
        FILE_MAP_ALL_ACCESS,
        0,
        0,
        sizeof(int)
    );

    if (shared_counter == NULL) {
        ReleaseMutex(mutex);
        return 0;
    }

    if (is_new)
        *shared_counter = 0;

    ReleaseMutex(mutex);

    return 1;
}

void shared_memory_close(void)
{
    shared_memory_release_leader();

    if (shared_counter != NULL)
        UnmapViewOfFile(shared_counter);

    if (mapping != NULL)
        CloseHandle(mapping);

    if (mutex != NULL)
        CloseHandle(mutex);
}

int shared_memory_try_become_leader(void)
{
    if (leader_owned)
        return 1;

    if (leader_mutex == NULL) {
        leader_mutex = CreateMutexA(
            NULL, FALSE, "Local\\ProcessCounterLeader"
        );

        if (leader_mutex == NULL)
            return 0;
    }

    DWORD result = WaitForSingleObject(leader_mutex, 0);

    if (result == WAIT_OBJECT_0 || result == WAIT_ABANDONED) {
        leader_owned = 1;
        return 1;
    }

    return 0;
}

void shared_memory_release_leader(void)
{
    if (leader_mutex != NULL) {
        if (leader_owned)
            ReleaseMutex(leader_mutex);

        CloseHandle(leader_mutex);

        leader_mutex = NULL;
        leader_owned = 0;
    }
}

static void lock_memory(void)
{
    WaitForSingleObject(mutex, INFINITE);
}

static void unlock_memory(void)
{
    ReleaseMutex(mutex);
}

#else

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <unistd.h>
#include <pthread.h>

#define SHM_NAME "/process_counter_memory"

typedef struct {
    int counter;
    pthread_mutex_t mutex;
} SharedData;

static int shm_fd = -1;
static int is_owner = 0;
static SharedData* shared_data = NULL;

static int leader_fd = -1;
static int leader_owned = 0;

static int* shared_counter = NULL;

int shared_memory_init(void)
{
    shm_fd = shm_open(SHM_NAME, O_CREAT | O_EXCL | O_RDWR, 0666);

    if (shm_fd >= 0) {
        is_owner = 1;

        if (ftruncate(shm_fd, sizeof(SharedData)) == -1)
            return 0;
    }
    else {
        shm_fd = shm_open(SHM_NAME, O_RDWR, 0666);

        if (shm_fd == -1)
            return 0;
    }

    shared_data = mmap(
        NULL,
        sizeof(SharedData),
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        shm_fd,
        0
    );

    if (shared_data == MAP_FAILED) {
        shared_data = NULL;
        return 0;
    }

    if (is_owner) {
        pthread_mutexattr_t attr;

        pthread_mutexattr_init(&attr);
        pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);

        pthread_mutex_init(&shared_data->mutex, &attr);

        pthread_mutexattr_destroy(&attr);

        shared_data->counter = 0;
    }

    shared_counter = &shared_data->counter;

    return 1;
}

void shared_memory_close(void)
{
    shared_memory_release_leader();

    if (shared_data != NULL)
        munmap(shared_data, sizeof(SharedData));

    if (shm_fd >= 0)
        close(shm_fd);

    if (is_owner)
        shm_unlink(SHM_NAME);
}

int shared_memory_try_become_leader(void)
{
    if (leader_owned)
        return 1;

    if (leader_fd == -1) {
        leader_fd = open(
            "/tmp/process_counter_leader.lock",
            O_CREAT | O_RDWR,
            0666
        );

        if (leader_fd == -1)
            return 0;

        int flags = fcntl(leader_fd, F_GETFD);

        if (flags == -1 ||
            fcntl(leader_fd, F_SETFD, flags | FD_CLOEXEC) == -1) {

            close(leader_fd);
            leader_fd = -1;
            return 0;
        }
    }

    if (flock(leader_fd, LOCK_EX | LOCK_NB) == 0) {
        leader_owned = 1;
        return 1;
    }

    return 0;
}

void shared_memory_release_leader(void)
{
    if (leader_fd >= 0) {
        if (leader_owned)
            flock(leader_fd, LOCK_UN);

        close(leader_fd);

        leader_fd = -1;
        leader_owned = 0;
    }
}

static void lock_memory(void)
{
    pthread_mutex_lock(&shared_data->mutex);
}

static void unlock_memory(void)
{
    pthread_mutex_unlock(&shared_data->mutex);
}

#endif

// Общие операции со счётчиком

int shared_counter_get(void)
{
    lock_memory();
    int value = *shared_counter;
    unlock_memory();

    return value;
}

void shared_counter_set(int value)
{
    lock_memory();
    *shared_counter = value;
    unlock_memory();
}

void shared_counter_add(int value)
{
    lock_memory();
    *shared_counter += value;
    unlock_memory();
}

void shared_counter_multiply(int value)
{
    lock_memory();
    *shared_counter *= value;
    unlock_memory();
}

void shared_counter_divide(int value)
{
    if (value == 0)
        return;

    lock_memory();
    *shared_counter /= value;
    unlock_memory();
}