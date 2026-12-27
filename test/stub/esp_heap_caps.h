#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#define MALLOC_CAP_INTERNAL 0
#define MALLOC_CAP_RTCRAM 1
#define MALLOC_CAP_DEFAULT 2
#define MALLOC_CAP_SPIRAM 1024
#define MALLOC_CAP_8BIT 0
#define MALLOC_CAP_DMA 4
extern size_t heap_free, heap_block;
static inline size_t heap_caps_get_free_size(int c) { (void)c; return heap_free; }
static inline size_t heap_caps_get_largest_free_block(int c) { (void)c; return heap_block; }
static inline size_t heap_caps_get_minimum_free_size(int c) { (void)c; return 0; }
/* The component's own memory, counted by the test, which can also refuse it. */
void *heap_caps_malloc(size_t n, int caps);
void *heap_caps_malloc_prefer(size_t n, size_t num, ...);
typedef void (*refused_cb)(size_t size, uint32_t caps, const char *by);
extern refused_cb s_refused_cb;
static inline int heap_caps_register_failed_alloc_callback(refused_cb cb) { s_refused_cb = cb; return 0; }
void test_free(void *p);
#define free test_free
#define muse_mp3s_open test_mp3s_open
