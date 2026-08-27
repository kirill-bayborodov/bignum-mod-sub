#include "bignum_mod_sub_benchmark_adapter.h"
#include <bignum.h>
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    unsigned char bytes[sizeof(bignum_t) * 4U];
} state_storage_t;

static benchmark_workload_t workload(void)
{
    return (benchmark_workload_t){
        .data_mode = "custom", .input_kind = "nonzero", .operation_kind = "sub-basic",
        .measure_mode = "kernel-only", .size_profile = "half", .capacity_profile = "normal",
        .seed = UINT64_C(12345), .warmup = 2U, .data_count = 4U
    };
}

int main(void)
{
    benchmark_adapter_t adapter;
    benchmark_workload_t w = workload();
    state_storage_t first, second;
    assert(bignum_mod_sub_benchmark_adapter_init(&adapter) == BIGNUM_MOD_SUB_BENCHMARK_STATUS_SUCCESS);
    assert(bignum_mod_sub_benchmark_adapter_init(NULL) == BIGNUM_MOD_SUB_BENCHMARK_STATUS_NULL_ARGUMENT);
    assert(bignum_mod_sub_benchmark_validate_workload(&w) == BIGNUM_MOD_SUB_BENCHMARK_STATUS_SUCCESS);
    w.operation_kind = "xor";
    assert(bignum_mod_sub_benchmark_validate_workload(&w) == BIGNUM_MOD_SUB_BENCHMARK_STATUS_INVALID_PROFILE);
    w = workload();
    assert(adapter.initialize(first.bytes, 0U, &w, NULL) == BENCHMARK_ADAPTER_STATUS_SUCCESS);
    assert(adapter.initialize(second.bytes, 0U, &w, NULL) == BENCHMARK_ADAPTER_STATUS_SUCCESS);
    assert(memcmp(first.bytes, second.bytes, adapter.state_size) == 0);
    assert(adapter.operation(first.bytes, 0U, &w, NULL) == BENCHMARK_ADAPTER_STATUS_SUCCESS);
    assert(adapter.checksum(first.bytes, 0U, NULL) != 0U);
    assert(adapter.operation(NULL, 0U, &w, NULL) == BENCHMARK_ADAPTER_STATUS_INPUT_ERROR);
    puts("bignum_mod_sub benchmark adapter: PASS");
    return 0;
}
