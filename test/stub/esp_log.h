#pragma once
#include <stdio.h>
#include <string.h>
extern char s_log[8000];   /* what was logged, for the test */
#define LOGGED(f, ...) snprintf(s_log + strlen(s_log), sizeof(s_log) - strlen(s_log), f "\n", ##__VA_ARGS__)
#define ESP_LOGI(t, f, ...) ((void)(t), LOGGED(f, ##__VA_ARGS__), printf("    I " f "\n", ##__VA_ARGS__))
#define ESP_LOGW(t, f, ...) ((void)(t), LOGGED(f, ##__VA_ARGS__), printf("    W " f "\n", ##__VA_ARGS__))
