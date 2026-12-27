#pragma once
void vTaskDelay(int ms);
__attribute__((weak)) __thread int sched_off;   /* only this task runs */
static inline void vTaskSuspendAll(void) { sched_off++; }
static inline int xTaskResumeAll(void) { sched_off--; return 1; }
