#include <stdint.h>
#include <stdio.h>
#include "bignum_mod_sub.h"

int main(void)
{
    bignum_t result = {{0}, 0};
    bignum_t a = {{10U}, 1U};
    bignum_t b = {{9U}, 1U};
    bignum_t modulus = {{17U}, 1U};
    if (bignum_mod_sub(&result, &a, &b, &modulus) != BIGNUM_MOD_SUB_SUCCESS ||
        result.len != 1U || result.words[0] != 1U) return 1;
    puts("bignum_mod_sub distribution runner: PASS");
    return 0;
}
