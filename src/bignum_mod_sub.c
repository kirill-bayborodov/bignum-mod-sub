/**
 * @file bignum_mod_sub.c
 * @brief C11 reference implementation for modular subtraction.
 */
#include "bignum_mod_sub.h"
#include <stdint.h>
#include <string.h>

_Static_assert(offsetof(bignum_t, len) == BIGNUM_CAPACITY * sizeof(uint64_t),
               "bignum_mod_sub assumes words precede len");

static size_t logical_length(const bignum_t *value)
{
    size_t length = value->len;
    while (length > 0U && value->words[length - 1U] == 0U) --length;
    return length;
}

static int compare_words(const uint64_t *left, size_t left_len,
                         const uint64_t *right, size_t right_len)
{
    if (left_len != right_len) return left_len > right_len ? 1 : -1;
    while (left_len > 0U) {
        --left_len;
        if (left[left_len] != right[left_len])
            return left[left_len] > right[left_len] ? 1 : -1;
    }
    return 0;
}

static void subtract_words(uint64_t *value, size_t *value_len,
                           const uint64_t *subtrahend, size_t sub_len)
{
    uint64_t borrow = 0U;
    for (size_t i = 0U; i < *value_len; ++i) {
        uint64_t sub = i < sub_len ? subtrahend[i] : 0U;
        uint64_t old = value[i];
        uint64_t next = old - sub - borrow;
        borrow = borrow ? (old <= sub) : (old < sub);
        value[i] = next;
    }
    while (*value_len > 0U && value[*value_len - 1U] == 0U) --*value_len;
}

bignum_mod_sub_status_t bignum_mod_sub(bignum_t *result,
                                        const bignum_t *a,
                                        const bignum_t *b,
                                        const bignum_t *modulus)
{
    bignum_t a_copy;
    bignum_t b_copy;
    bignum_t modulus_copy;
    bignum_t candidate;
    size_t a_len;
    size_t b_len;
    size_t modulus_len;
    size_t candidate_len;

    if (result == NULL || a == NULL || b == NULL || modulus == NULL)
        return BIGNUM_MOD_SUB_ERROR_NULL_ARG;
    if (a->len > BIGNUM_CAPACITY || b->len > BIGNUM_CAPACITY || modulus->len > BIGNUM_CAPACITY)
        return BIGNUM_MOD_SUB_ERROR_LENGTH;

    a_copy = *a;
    b_copy = *b;
    modulus_copy = *modulus;
    a_len = logical_length(&a_copy);
    b_len = logical_length(&b_copy);
    modulus_len = logical_length(&modulus_copy);
    if (modulus_len == 0U) return BIGNUM_MOD_SUB_ERROR_MODULUS_ZERO;
    if (compare_words(a_copy.words, a_len, modulus_copy.words, modulus_len) >= 0 ||
        compare_words(b_copy.words, b_len, modulus_copy.words, modulus_len) >= 0)
        return BIGNUM_MOD_SUB_ERROR_OPERAND_RANGE;

    memset(&candidate, 0, sizeof(candidate));
    if (compare_words(a_copy.words, a_len, b_copy.words, b_len) >= 0) {
        candidate_len = a_len;
        memcpy(candidate.words, a_copy.words, candidate_len * sizeof(uint64_t));
        subtract_words(candidate.words, &candidate_len, b_copy.words, b_len);
    } else {
        candidate_len = modulus_len;
        memcpy(candidate.words, modulus_copy.words, candidate_len * sizeof(uint64_t));
        subtract_words(candidate.words, &candidate_len, b_copy.words, b_len);
        uint64_t carry = 0U;
        for (size_t i = 0U; i < a_len; ++i) {
            uint64_t old = candidate.words[i];
            uint64_t next = old + a_copy.words[i] + carry;
            uint64_t first = old + a_copy.words[i];
            uint64_t first_carry = first < old;
            uint64_t second_carry = next < first;
            candidate.words[i] = next;
            carry = (first_carry | second_carry) != 0U;
        }
        for (size_t i = a_len; carry != 0U && i < candidate_len; ++i) {
            uint64_t old = candidate.words[i];
            candidate.words[i] = old + 1U;
            carry = candidate.words[i] == 0U;
        }
    }

    candidate.len = candidate_len;
    *result = candidate;
    return BIGNUM_MOD_SUB_SUCCESS;
}
