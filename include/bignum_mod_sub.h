/**
 * @file bignum_mod_sub.h
 * @brief Public API for modular subtraction of fixed-capacity unsigned bignums.
 * @details The operation computes (a - b) modulo modulus for two residues.
 * It selects direct subtraction or the wrapped `modulus - b + a` path and
 * publishes the result only after all validation and arithmetic have succeeded.
 */
#ifndef BIGNUM_MOD_SUB_H
#define BIGNUM_MOD_SUB_H

#include <bignum.h>
#include <stddef.h>

#ifndef BIGNUM_CAPACITY
#error "bignum.h must define BIGNUM_CAPACITY"
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum bignum_mod_sub_status {
    BIGNUM_MOD_SUB_SUCCESS = 0, /**< Modular difference was published. */
    BIGNUM_MOD_SUB_ERROR_NULL_ARG = -1, /**< A required pointer was NULL. */
    BIGNUM_MOD_SUB_ERROR_LENGTH = -2, /**< An input length exceeds capacity. */
    BIGNUM_MOD_SUB_ERROR_MODULUS_ZERO = -3, /**< The logical modulus is zero. */
    BIGNUM_MOD_SUB_ERROR_OPERAND_RANGE = -4 /**< An operand is not smaller than the modulus. */
} bignum_mod_sub_status_t;

/**
 * @brief Computes `(a - b) mod modulus` for reduced residues.
 * @details The inputs are read-only and may have dirty physical tails above
 * their logical lengths. Both operands must be strictly less than the non-zero
 * logical modulus; this precondition enables one conditional subtraction.
 * Exact aliasing of `result` with any input is supported. The result is first
 * computed in private bounded storage and is byte-for-byte unchanged on error.
 * @param[out] result Destination bignum; exact aliasing with an input is valid.
 * @param[in] a First reduced residue.
 * @param[in] b Second reduced residue.
 * @param[in] modulus Non-zero modulus greater than both operands.
 * @return A named status describing success or the rejected precondition.
 * @pre All non-NULL pointers reference live bignum_t storage. Each `len` is at
 * most BIGNUM_CAPACITY; `modulus` is non-zero and `a,b < modulus`.
 * @post On success `result` is normalized and less than `modulus`; inputs are
 * unchanged unless `result` aliases one of them.
 * @warning Concurrent callers must not share a writable result object.
 * @complexity O(BIGNUM_CAPACITY) time and O(BIGNUM_CAPACITY) private space.
 */
bignum_mod_sub_status_t bignum_mod_sub(
    bignum_t *result,
    const bignum_t *a,
    const bignum_t *b,
    const bignum_t *modulus);

#ifdef __cplusplus
}
#endif

#endif /* BIGNUM_MOD_SUB_H */
