#pragma once
#include <pthread.h>
#include <stdlib.h>
typedef pthread_mutex_t *SemaphoreHandle_t;
static inline SemaphoreHandle_t xSemaphoreCreateMutex(void)
{
    static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;   /* there's one */
    return &m;
}
#define xSemaphoreTake(m, t) pthread_mutex_lock(m)
#define xSemaphoreGive(m) pthread_mutex_unlock(m)
