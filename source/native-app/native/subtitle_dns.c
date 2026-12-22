// SPDX-License-Identifier: GPL-3.0-or-later
// Console DNS on the subtitle request's existing background thread.
#include "console_curl.h"
#include <arpa/inet.h>
#include <netdb.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

extern int sceNetPoolCreate(const char *, int, int);
extern int sceNetPoolDestroy(int);
extern int sceNetResolverCreate(const char *, int, int);
extern int sceNetResolverStartNtoa(int, const char *, struct in_addr *, int, int, int);
extern int sceNetResolverDestroy(int);

int console_curl_resolve_ipv4(const char *name, char *output, size_t output_size,
                             int timeout_ms)
{
    if (name == NULL || name[0] == '\0' || strnlen(name, 254) > 253 ||
        output == NULL || output_size < INET_ADDRSTRLEN || timeout_ms < 1 || timeout_ms > 5000)
        return EAI_FAIL;
    output[0] = '\0';
    struct in_addr address;
    if (inet_pton(AF_INET, name, &address) != 1)
    {
        /* A separate name per lookup avoids collisions with playback's pools
         * and with another subtitle request being cancelled or superseded.
         * Allocate no worker threads and release both resources on every path. */
        static atomic_uint serial;
        char pool_name[32];
        snprintf(pool_name, sizeof(pool_name), "nuv_sub_dns_%08x",
                 atomic_fetch_add_explicit(&serial, 1, memory_order_relaxed));
        const int pool = sceNetPoolCreate(pool_name, 16 * 1024, 0);
        if (pool < 0)
            return EAI_MEMORY;
        const int resolver = sceNetResolverCreate(pool_name, pool, 0);
        int result = EAI_FAIL;
        if (resolver >= 0)
        {
            /* A positive retry count works with either SDK interpretation
             * (attempts or retries). Two half-budget waits cannot exceed the
             * caller's DNS budget. The request layer owns its one fresh retry. */
            const int per_try_us = timeout_ms * 1000 / 2;
            result = sceNetResolverStartNtoa(resolver, name, &address,
                                             per_try_us, 1, 0) < 0 ? EAI_NONAME : 0;
            (void)sceNetResolverDestroy(resolver);
        }
        (void)sceNetPoolDestroy(pool);
        if (result != 0)
            return result;
    }
    return inet_ntop(AF_INET, &address, output, (socklen_t)output_size) != NULL ? 0 : EAI_FAIL;
}
