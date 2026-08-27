#include "bignum_mod_sub.h"
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct { unsigned failures; } worker_arg_t;

static void *worker(void *opaque)
{
    worker_arg_t *arg = opaque;
    for (unsigned i = 0U; i < 4000U; ++i) {
        bignum_t a = {.words = {[0] = (uint64_t)(i + 3U)}, .len = 1U};
        bignum_t b = {.words = {[0] = (uint64_t)(i % 3U)}, .len = 1U};
        bignum_t m = {.words = {[0] = UINT64_C(1000003)}, .len = 1U};
        bignum_t out = {0};
        uint64_t expected = (a.words[0] + m.words[0] - b.words[0]) % m.words[0];
        if (bignum_mod_sub(&out, &a, &b, &m) != BIGNUM_MOD_SUB_SUCCESS ||
            out.len != 1U || out.words[0] != expected)
            ++arg->failures;
    }
    return NULL;
}

int main(void)
{
    pthread_t threads[4];
    worker_arg_t args[4] = {0};
    for (size_t i = 0U; i < 4U; ++i) assert(pthread_create(&threads[i], NULL, worker, &args[i]) == 0);
    for (size_t i = 0U; i < 4U; ++i) { assert(pthread_join(threads[i], NULL) == 0); assert(args[i].failures == 0U); }
    puts("bignum_mod_sub MT tests: PASS");
    return 0;
}
