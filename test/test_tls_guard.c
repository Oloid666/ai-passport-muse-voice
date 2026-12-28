/* Host test for component/muse_tls_guard.c (built with -DMUSE_TLS_GUARD_HOST, no ESP-IDF).
 * Checks the wrapped network read fails a record that would run off the dynamic RX buffer,
 * including the case where the write would start exactly at (or past) the buffer end, and
 * does not touch a normal read or the stack-based record-header peek. */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned char *in_buf, *in_hdr; } muse_tls_guard_ssl;
typedef struct { muse_tls_guard_ssl ssl; int server_fd; } esp_tls_t;
#define GUARD_BAD_INPUT (-0x7100)

int __wrap_mbedtls_net_recv(void *ctx, unsigned char *to, size_t len);

static int real_called;
int __real_mbedtls_net_recv(void *ctx, unsigned char *to, size_t len)
{
    (void)ctx; (void)to; (void)len; real_called = 1; return 0;
}

/* 1 if the guard BLOCKED (failed the read, real recv not called); 0 if it let the read through. */
static int blocked(esp_tls_t *t, unsigned char *to, size_t len)
{
    real_called = 0;
    int r = __wrap_mbedtls_net_recv(&t->server_fd, to, len);
    return r == GUARD_BAD_INPUT && !real_called;
}

struct dynbuf { int state; unsigned int len; unsigned char buf[]; };

int main(void)
{
    unsigned N = 853;
    struct dynbuf *b = calloc(1, sizeof *b + N);
    b->len = N;
    unsigned char *in = b->buf, *end = in + N, stack_head[8];
    esp_tls_t t;
    memset(&t, 0, sizeof t);
    t.ssl.in_buf = in;

    int fail = 0;
    #define CHECK(cond, name) do { if (!(cond)) { printf("FAIL: %s\n", name); fail = 1; } } while (0)

    t.ssl.in_hdr = in;   /* reads land in the dynamic buffer */
    CHECK( blocked(&t, end,        100), "start exactly at buffer end must be blocked");   /* the hole */
    CHECK( blocked(&t, end + 10,    50), "start past buffer end must be blocked");
    CHECK( blocked(&t, end - 20,   100), "start inside but not enough room must be blocked");
    CHECK(!blocked(&t, end - 200,  100), "a normal read that fits must pass");
    CHECK(!blocked(&t, in,           1), "a tiny read that fits must pass");

    t.ssl.in_hdr = stack_head;   /* record-header peek: in_hdr on the stack, outside in_buf */
    CHECK(!blocked(&t, stack_head, 5), "the stack header peek must not be touched");

    t.ssl.in_buf = NULL;         /* before any buffer exists */
    CHECK(!blocked(&t, stack_head, 5), "no buffer yet must pass");

    free(b);
    puts(fail ? "tls guard FAILED" : "tls guard ok");
    return fail;
}
