#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef void (*muse_link_req_cb)(void *ctx, int status, const uint8_t *data, size_t len, bool end);
bool muse_link_req_ready(void);
int64_t muse_link_req_open(const char *verb, const char *path, const char *const *headers, bool end_body,
                           muse_link_req_cb cb, void *ctx);
void muse_link_req_cancel(int64_t id);
