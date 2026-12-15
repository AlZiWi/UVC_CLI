#ifndef LIBUVC_PTHREAD_COMPAT_H
#define LIBUVC_PTHREAD_COMPAT_H

#include <errno.h>
#include <stdint.h>
#include <windows.h>

typedef struct {
  CRITICAL_SECTION handle;
} pthread_mutex_t;

typedef CONDITION_VARIABLE pthread_cond_t;
typedef HANDLE pthread_t;

#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 1

static int clock_gettime(int clock_id, struct timespec *time) {
  if (clock_id == CLOCK_MONOTONIC) {
    LARGE_INTEGER counter;
    LARGE_INTEGER frequency;

    if (!QueryPerformanceCounter(&counter) ||
        !QueryPerformanceFrequency(&frequency))
      return -1;
    time->tv_sec = (long)(counter.QuadPart / frequency.QuadPart);
    time->tv_nsec = (long)(((counter.QuadPart % frequency.QuadPart) * 1000000000LL) /
        frequency.QuadPart);
    return 0;
  }

  {
    FILETIME file_time;
    ULARGE_INTEGER ticks;

    GetSystemTimeAsFileTime(&file_time);
    ticks.LowPart = file_time.dwLowDateTime;
    ticks.HighPart = file_time.dwHighDateTime;
    ticks.QuadPart -= 116444736000000000ULL;
    time->tv_sec = (long)(ticks.QuadPart / 10000000ULL);
    time->tv_nsec = (long)((ticks.QuadPart % 10000000ULL) * 100);
  }
  return 0;
}

static int pthread_mutex_init(pthread_mutex_t *mutex, const void *attributes) {
  (void)attributes;
  InitializeCriticalSection(&mutex->handle);
  return 0;
}

static int pthread_mutex_destroy(pthread_mutex_t *mutex) {
  DeleteCriticalSection(&mutex->handle);
  return 0;
}

static int pthread_mutex_lock(pthread_mutex_t *mutex) {
  EnterCriticalSection(&mutex->handle);
  return 0;
}

static int pthread_mutex_unlock(pthread_mutex_t *mutex) {
  LeaveCriticalSection(&mutex->handle);
  return 0;
}

static int pthread_cond_init(pthread_cond_t *condition, const void *attributes) {
  (void)attributes;
  InitializeConditionVariable(condition);
  return 0;
}

static int pthread_cond_destroy(pthread_cond_t *condition) {
  (void)condition;
  return 0;
}

static int pthread_cond_wait(pthread_cond_t *condition, pthread_mutex_t *mutex) {
  return SleepConditionVariableCS(condition, &mutex->handle, INFINITE) ? 0 : GetLastError();
}

static int pthread_cond_timedwait(pthread_cond_t *condition,
    pthread_mutex_t *mutex, const struct timespec *deadline) {
  struct timespec now;
  int64_t timeout_ns;
  DWORD timeout_ms;

  clock_gettime(CLOCK_REALTIME, &now);
  timeout_ns = ((int64_t)deadline->tv_sec - now.tv_sec) * 1000000000LL +
      deadline->tv_nsec - now.tv_nsec;
  if (timeout_ns <= 0)
    return ETIMEDOUT;
  timeout_ms = (DWORD)((timeout_ns + 999999) / 1000000);
  if (timeout_ms == 0)
    timeout_ms = 1;
  if (!SleepConditionVariableCS(condition, &mutex->handle, timeout_ms)) {
    DWORD error = GetLastError();
    return error == ERROR_TIMEOUT ? ETIMEDOUT : (int)error;
  }
  return 0;
}

static int pthread_cond_broadcast(pthread_cond_t *condition) {
  WakeAllConditionVariable(condition);
  return 0;
}

struct libuvc_thread_start {
  void *(*function)(void *);
  void *argument;
};

static DWORD WINAPI libuvc_thread_entry(void *argument) {
  struct libuvc_thread_start *start = argument;
  start->function(start->argument);
  free(start);
  return 0;
}

static int pthread_create(pthread_t *thread, const void *attributes,
    void *(*function)(void *), void *argument) {
  struct libuvc_thread_start *start;
  (void)attributes;

  start = malloc(sizeof(*start));
  if (!start)
    return ENOMEM;
  start->function = function;
  start->argument = argument;
  *thread = CreateThread(NULL, 0, libuvc_thread_entry, start, 0, NULL);
  if (!*thread) {
    int error = (int)GetLastError();
    free(start);
    return error;
  }
  return 0;
}

static int pthread_join(pthread_t thread, void **value) {
  DWORD result;
  (void)value;

  result = WaitForSingleObject(thread, INFINITE);
  CloseHandle(thread);
  return result == WAIT_OBJECT_0 ? 0 : (int)GetLastError();
}

#endif