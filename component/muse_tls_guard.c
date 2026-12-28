/*
 * AI Passport Muse voice (unofficial). Licensed under the Apache License,
 * Version 2.0; see LICENSE.
 */
/* Stops a TLS record that is longer than the buffer ESP-IDF made for it: the read fails and the
 * connection is closed, so nothing is written past the end of that buffer. It wraps the network-read
 * function the TLS stack calls (only esp-tls uses mbedtls_net_recv), so ESP-IDF itself is not changed
 * and no extra memory is used. Built in only when replies are said aloud (see CMakeLists.txt).
 *
 * The dynamic RX buffer's small header (state, length, then the bytes) mirrors ESP-IDF 6.0.3's
 * struct esp_mbedtls_ssl_buf (components/mbedtls/port/dynamic/esp_mbedtls_dynamic_impl.h). The
 * compile-time checks below fail the build if that assumption, or the ESP-IDF version, no longer holds. */
#define MBEDTLS_ALLOW_PRIVATE_ACCESS
#include <stddef.h>

#ifdef MUSE_TLS_GUARD_HOST
/* Self-contained stand-in for the host test (test/test_tls_guard.c): no ESP-IDF needed. Only the two
 * fields the guard reads are modelled; the pointer arithmetic is exactly the same as on the board. */
typedef struct { unsigned char *in_buf, *in_hdr; } muse_tls_guard_ssl;
typedef struct { muse_tls_guard_ssl ssl; int server_fd; } esp_tls_t;
#define GUARD_IN_BUF(s) ((s)->in_buf)
#define GUARD_IN_HDR(s) ((s)->in_hdr)
#define GUARD_LOGE()    ((void)0)
#define GUARD_BAD_INPUT (-0x7100)
#else
#include "mbedtls/ssl.h"
#include "mbedtls/net_sockets.h"
#include "esp_tls.h"
#include "esp_tls_private.h"
#include "esp_log.h"
#include "esp_idf_version.h"
#if !(ESP_IDF_VERSION_MAJOR == 6 && ESP_IDF_VERSION_MINOR == 0 && ESP_IDF_VERSION_PATCH == 3)
#error "muse_tls_guard assumes ESP-IDF 6.0.3's dynamic mbedtls RX buffer layout and esp-tls BIO wiring; re-check both before changing this."
#endif
#if !defined(CONFIG_MBEDTLS_DYNAMIC_BUFFER)
#error "muse_tls_guard guards the dynamic per-record RX buffer: build with CONFIG_MBEDTLS_DYNAMIC_BUFFER. Without it the RX buffer is fixed-size and these pointer assumptions do not hold."
#endif
#define GUARD_IN_BUF(s) ((s)->MBEDTLS_PRIVATE(in_buf))
#define GUARD_IN_HDR(s) ((s)->MBEDTLS_PRIVATE(in_hdr))
#define GUARD_LOGE()    ESP_LOGE("tls_guard", "TLS record too long, closing")
#define GUARD_BAD_INPUT MBEDTLS_ERR_SSL_BAD_INPUT_DATA
#endif

/* Head of ESP-IDF 6.0.3's dynamic RX buffer; its bytes start at offset 8 on this 32-bit target. */
struct guard_dynbuf { int state; unsigned int len; unsigned char buf[]; };
_Static_assert(offsetof(struct guard_dynbuf, buf) == 8, "dynamic RX buffer header size changed; re-check esp_mbedtls_dynamic_impl.h");
_Static_assert(sizeof(struct guard_dynbuf) == 8, "dynamic RX buffer header size changed; re-check esp_mbedtls_dynamic_impl.h");

int __real_mbedtls_net_recv(void *ctx, unsigned char *to, size_t len);

int __wrap_mbedtls_net_recv(void *ctx, unsigned char *to, size_t len)
{
    const esp_tls_t *t = (const esp_tls_t *)((const char *)ctx - offsetof(esp_tls_t, server_fd));
    const unsigned char *in  = GUARD_IN_BUF(&t->ssl);
    const unsigned char *hdr = GUARD_IN_HDR(&t->ssl);
    if (in) {
        const struct guard_dynbuf *b = (const struct guard_dynbuf *)(in - offsetof(struct guard_dynbuf, buf));
        const unsigned char *end = in + b->len;
        /* Guard only reads that land in the dynamic RX buffer. mbedtls writes at in_hdr + in_left; while it
         * peeks a record header in_hdr points at a small stack array (outside in_buf) -> leave those alone.
         * Inside the buffer, a start at or past the end, or one with less room left than wanted, would run
         * off the end: fail the read instead. */
        if (hdr >= in && hdr < end) {
            if (to < in || to >= end || (size_t)(end - to) < len) {
                GUARD_LOGE();
                return GUARD_BAD_INPUT;
            }
        }
    }
    return __real_mbedtls_net_recv(ctx, to, len);
}
