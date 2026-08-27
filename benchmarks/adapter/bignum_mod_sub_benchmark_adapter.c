#include "bignum_mod_sub_benchmark_adapter.h"
#include "bignum_mod_sub.h"
#include <bignum.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define FNV_OFFSET UINT64_C(1469598103934665603)
#define FNV_PRIME UINT64_C(1099511628211)

typedef struct {
    bignum_t a;
    bignum_t b;
    bignum_t modulus;
    bignum_t result;
} bignum_mod_sub_benchmark_state_t;

static int allowed(const char *value, const char *const *values)
{
    if (value == NULL || values == NULL) return 0;
    for (size_t i = 0U; values[i] != NULL; ++i)
        if (strcmp(value, values[i]) == 0) return 1;
    return 0;
}

bignum_mod_sub_benchmark_status_t bignum_mod_sub_benchmark_validate_workload(
    const benchmark_workload_t *workload)
{
    static const char *const inputs[] = {"zero", "nonzero", "mixed", NULL};
    static const char *const operations[] = {"sub-basic", NULL};
    static const char *const measures[] = {"end-to-end", "kernel-only", NULL};
    static const char *const sizes[] = {"one", "quarter", "half", "variable", "near-capacity", NULL};
    static const char *const capacities[] = {"normal", "near-capacity", NULL};
    if (workload == NULL) return BIGNUM_MOD_SUB_BENCHMARK_STATUS_NULL_ARGUMENT;
    if (!allowed(workload->input_kind, inputs) || !allowed(workload->operation_kind, operations) ||
        !allowed(workload->measure_mode, measures) || !allowed(workload->size_profile, sizes) ||
        !allowed(workload->capacity_profile, capacities))
        return BIGNUM_MOD_SUB_BENCHMARK_STATUS_INVALID_PROFILE;
    return BIGNUM_MOD_SUB_BENCHMARK_STATUS_SUCCESS;
}

static uint64_t next_value(uint64_t *state)
{
    *state ^= *state << 7U;
    *state ^= *state >> 9U;
    *state ^= *state << 8U;
    return *state;
}

static size_t choose_length(const benchmark_workload_t *workload, uint64_t value)
{
    if (strcmp(workload->size_profile, "one") == 0) return 1U;
    if (strcmp(workload->size_profile, "quarter") == 0) return BIGNUM_CAPACITY / 4U == 0U ? 1U : BIGNUM_CAPACITY / 4U;
    if (strcmp(workload->size_profile, "half") == 0) return BIGNUM_CAPACITY / 2U == 0U ? 1U : BIGNUM_CAPACITY / 2U;
    if (strcmp(workload->size_profile, "near-capacity") == 0 || strcmp(workload->capacity_profile, "near-capacity") == 0)
        return BIGNUM_CAPACITY;
    return 1U + (size_t)(value % BIGNUM_CAPACITY);
}

static benchmark_adapter_status_t initialize(void *state, uint64_t index,
    const benchmark_workload_t *workload, void *context)
{
    bignum_mod_sub_benchmark_state_t *record = state;
    uint64_t seed;
    size_t length;
    (void)context;
    if (record == NULL || workload == NULL ||
        bignum_mod_sub_benchmark_validate_workload(workload) != BIGNUM_MOD_SUB_BENCHMARK_STATUS_SUCCESS)
        return BENCHMARK_ADAPTER_STATUS_INPUT_ERROR;
    memset(record, 0, sizeof(*record));
    seed = workload->seed ^ (index + UINT64_C(0x9E3779B97F4A7C15));
    length = choose_length(workload, next_value(&seed));
    record->modulus.len = length;
    record->a.len = length;
    record->b.len = length;
    for (size_t i = 0U; i < length; ++i) {
        record->modulus.words[i] = next_value(&seed) | UINT64_C(1);
        record->a.words[i] = next_value(&seed);
        record->b.words[i] = next_value(&seed);
    }
    for (size_t i = 0U; i < length; ++i)
        record->modulus.words[i] = UINT64_MAX;
    record->modulus.words[length - 1U] = UINT64_C(0x7FFFFFFFFFFFFFFF);
    record->a.words[length - 1U] &= UINT64_C(0x3FFFFFFFFFFFFFFF);
    record->b.words[length - 1U] &= UINT64_C(0x3FFFFFFFFFFFFFFF);
    if (strcmp(workload->input_kind, "zero") == 0 ||
        (strcmp(workload->input_kind, "mixed") == 0 && (index & 1U) == 0U)) {
        memset(&record->a, 0, sizeof(record->a));
        memset(&record->b, 0, sizeof(record->b));
    }
    return BENCHMARK_ADAPTER_STATUS_SUCCESS;
}

static benchmark_adapter_status_t operation(void *state, uint64_t iteration,
    const benchmark_workload_t *workload, void *context)
{
    bignum_mod_sub_benchmark_state_t *record = state;
    (void)iteration; (void)workload; (void)context;
    if (record == NULL) return BENCHMARK_ADAPTER_STATUS_INPUT_ERROR;
    return bignum_mod_sub(&record->result, &record->a, &record->b, &record->modulus) == BIGNUM_MOD_SUB_SUCCESS
        ? BENCHMARK_ADAPTER_STATUS_SUCCESS : BENCHMARK_ADAPTER_STATUS_OPERATION_ERROR;
}

static uint64_t checksum(const void *state, uint64_t iteration, void *context)
{
    const bignum_mod_sub_benchmark_state_t *record = state;
    uint64_t value = FNV_OFFSET;
    (void)context;
    if (record == NULL) return 0U;
    for (size_t i = 0U; i < BIGNUM_CAPACITY; ++i) {
        value ^= record->result.words[i]; value *= FNV_PRIME;
    }
    value ^= record->result.len ^ iteration; value *= FNV_PRIME;
    return value;
}

bignum_mod_sub_benchmark_status_t bignum_mod_sub_benchmark_adapter_init(benchmark_adapter_t *adapter)
{
    if (adapter == NULL) return BIGNUM_MOD_SUB_BENCHMARK_STATUS_NULL_ARGUMENT;
    *adapter = (benchmark_adapter_t){
        .benchmark_name = "bignum_mod_sub",
        .state_size = sizeof(bignum_mod_sub_benchmark_state_t),
        .success_code = BENCHMARK_ADAPTER_STATUS_SUCCESS,
        .adapter_context = NULL,
        .initialize = initialize,
        .operation = operation,
        .checksum = checksum
    };
    return BIGNUM_MOD_SUB_BENCHMARK_STATUS_SUCCESS;
}
