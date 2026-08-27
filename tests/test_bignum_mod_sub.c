#include "bignum_mod_sub.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static size_t norm(const bignum_t *x)
{
    size_t n = x->len;
    while (n != 0U && x->words[n - 1U] == 0U) --n;
    return n;
}

static int cmp(const bignum_t *a, const bignum_t *b)
{
    size_t an = norm(a), bn = norm(b);
    if (an != bn) return an > bn ? 1 : -1;
    while (an != 0U) {
        --an;
        if (a->words[an] != b->words[an]) return a->words[an] > b->words[an] ? 1 : -1;
    }
    return 0;
}

static void oracle(bignum_t *out, const bignum_t *a, const bignum_t *b, const bignum_t *m)
{
    memset(out, 0, sizeof(*out));
    if (cmp(a, b) >= 0) {
        size_t n = norm(a); uint64_t borrow = 0U;
        for (size_t i = 0U; i < n; ++i) {
            uint64_t bv = i < norm(b) ? b->words[i] : 0U;
            uint64_t av = a->words[i];
            out->words[i] = av - bv - borrow;
            borrow = borrow ? av <= bv : av < bv;
        }
        out->len = n;
    } else {
        size_t n = norm(m), bn = norm(b), an = norm(a); uint64_t borrow = 0U;
        for (size_t i = 0U; i < n; ++i) {
            uint64_t bv = i < bn ? b->words[i] : 0U, mv = m->words[i];
            out->words[i] = mv - bv - borrow;
            borrow = borrow ? mv <= bv : mv < bv;
        }
        uint64_t carry = 0U;
        for (size_t i = 0U; i < an; ++i) {
            uint64_t old = out->words[i], av = a->words[i];
            uint64_t first = old + av, next = first + carry;
            carry = (first < old) | (next < first);
            out->words[i] = next;
        }
        for (size_t i = an; i < n && carry != 0U; ++i) {
            ++out->words[i]; carry = out->words[i] == 0U;
        }
        out->len = n;
    }
    while (out->len != 0U && out->words[out->len - 1U] == 0U) --out->len;
}

static void expect_equal(const bignum_t *x, const bignum_t *y)
{
    assert(x->len == y->len);
    assert(memcmp(x->words, y->words, sizeof(x->words)) == 0);
}

static void test_contract(void)
{
    bignum_t r = {.words = {[0] = 7U}, .len = 1U};
    bignum_t a = {.words = {[0] = 3U}, .len = 1U};
    bignum_t b = {.words = {[0] = 5U}, .len = 1U};
    bignum_t m = {.words = {[0] = 11U}, .len = 1U};
    bignum_t expected = {.words = {[0] = 9U}, .len = 1U};
    assert(bignum_mod_sub(NULL, &a, &b, &m) == BIGNUM_MOD_SUB_ERROR_NULL_ARG);
    assert(bignum_mod_sub(&r, NULL, &b, &m) == BIGNUM_MOD_SUB_ERROR_NULL_ARG);
    assert(bignum_mod_sub(&r, &a, NULL, &m) == BIGNUM_MOD_SUB_ERROR_NULL_ARG);
    assert(bignum_mod_sub(&r, &a, &b, NULL) == BIGNUM_MOD_SUB_ERROR_NULL_ARG);
    m.len = BIGNUM_CAPACITY + 1U; bignum_t saved = r;
    assert(bignum_mod_sub(&r, &a, &b, &m) == BIGNUM_MOD_SUB_ERROR_LENGTH); expect_equal(&r, &saved);
    m.len = 0U; assert(bignum_mod_sub(&r, &a, &b, &m) == BIGNUM_MOD_SUB_ERROR_MODULUS_ZERO); expect_equal(&r, &saved);
    m = (bignum_t){.words = {[0] = 5U}, .len = 1U};
    assert(bignum_mod_sub(&r, &a, &b, &m) == BIGNUM_MOD_SUB_ERROR_OPERAND_RANGE); expect_equal(&r, &saved);
    m.words[0] = 11U; a.words[0] = 3U; b.words[0] = 5U;
    assert(bignum_mod_sub(&r, &a, &b, &m) == BIGNUM_MOD_SUB_SUCCESS); expect_equal(&r, &expected);
    a.words[0] = 6U; b.words[0] = 6U;
    expected = (bignum_t){0};
    assert(bignum_mod_sub(&r, &a, &b, &m) == BIGNUM_MOD_SUB_SUCCESS); expect_equal(&r, &expected);
}

static uint64_t next_random(uint64_t *state)
{
    *state ^= *state << 7; *state ^= *state >> 9; return *state * UINT64_C(0x9E3779B97F4A7C15);
}

static void test_randomized(void)
{
    uint64_t state = UINT64_C(0x123456789ABCDEF0);
    for (unsigned trial = 0U; trial < 20000U; ++trial) {
        bignum_t a = {0}, b = {0}, m = {0}, got = {0}, expected = {0};
        size_t n = 1U + (size_t)(next_random(&state) % BIGNUM_CAPACITY);
        m.len = n; m.words[n - 1U] = 1U + (next_random(&state) & UINT64_C(0x7fffffffffffffff));
        for (size_t i = 0U; i + 1U < n; ++i) m.words[i] = next_random(&state);
        a.len = n; b.len = n;
        for (size_t i = 0U; i < n; ++i) { a.words[i] = next_random(&state); b.words[i] = next_random(&state); }
        while (cmp(&a, &m) >= 0) { a.words[n - 1U] >>= 1U; if (a.words[n - 1U] == 0U) --a.len; }
        while (cmp(&b, &m) >= 0) { b.words[n - 1U] >>= 1U; if (b.words[n - 1U] == 0U) --b.len; }
        if (n < BIGNUM_CAPACITY) {
            a.words[BIGNUM_CAPACITY - 1U] = UINT64_C(0xDEADBEEFDEADBEEF);
            b.words[BIGNUM_CAPACITY - 1U] = UINT64_C(0xCAFEBABECAFEBABE);
        }
        oracle(&expected, &a, &b, &m);
        assert(bignum_mod_sub(&got, &a, &b, &m) == BIGNUM_MOD_SUB_SUCCESS);
        expect_equal(&got, &expected);
        bignum_t alias = a;
        assert(bignum_mod_sub(&alias, &alias, &b, &m) == BIGNUM_MOD_SUB_SUCCESS);
        expect_equal(&alias, &expected);
    }
}

int main(void)
{
    test_contract();
    test_randomized();
    puts("bignum_mod_sub C11 tests: PASS");
    return 0;
}
