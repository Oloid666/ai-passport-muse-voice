#pragma once
#include <stdint.h>
#define portMAX_DELAY 0
#define pdMS_TO_TICKS(x) (x)
#include <pthread.h>
/* Interrupts off: here, one thread at a time. */
typedef unsigned UBaseType_t;
extern pthread_mutex_t s_ints;
#define portSET_INTERRUPT_MASK_FROM_ISR() (pthread_mutex_lock(&s_ints), 0u)
#define portCLEAR_INTERRUPT_MASK_FROM_ISR(was) ((void)(was), (void)pthread_mutex_unlock(&s_ints))
