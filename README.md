# bignum-mod-sub

`bignum-mod-sub` is a standalone C11 and x86-64 YASM module that computes `(a - b) mod modulus` for fixed-capacity unsigned `bignum_t` values. The production path uses a direct System V AMD64 implementation with private stack workspace and transactional result publication.

## Distribution

The repository uses `bignum-core` as a Git submodule and consumes the public `benchmark-framework` distribution as a library artifact.

| Component | Location | Purpose |
|---|---|---|
| `bignum-core` | `libs/bignum-core` | Defines `bignum_t`, `BIGNUM_CAPACITY`, and the fixed-width storage layout |
| `benchmark-framework` | `libs/benchmark-framework/dist` | Provides the public C11 benchmark header, static library, tools, profiles, and documentation |
| `bignum-mod-sub` | `dist/` after `make dist` | Contains the distributable header, static archive, license, README, and test runner |

Clone the project with its core submodule:

```bash
git clone --recurse-submodules https://github.com/kirill-bayborodov/bignum-mod-sub.git
cd bignum-mod-sub
git submodule update --init --recursive
```

## Features

- **Modular subtraction:** Computes `(a - b) mod modulus` for reduced residues.
- **C11 reference:** Portable baseline with explicit validation, normalization, and transactional publication.
- **Optimized ASM path:** x86-64 YASM implementation conforming to the System V AMD64 ABI and containing no calls.
- **Alias support:** `result` may exactly alias `a`, `b`, or `modulus`.
- **Safety contract:** NULL arguments, invalid lengths, zero modulus, and unreduced operands are rejected without changing `result`.
- **Dirty-tail tolerance:** Words above logical `len` are ignored on input and normalized on successful output.
- **Verification:** Deterministic, randomized, multithreaded, sanitizer, benchmark-adapter, and distribution tests are included.
- **Reproducible benchmarks:** ST and MT runners use deterministic seeds and the public benchmark-framework protocol.

## Dependencies

| Dependency | Purpose |
|---|---|
| `make` | Build, test, benchmark, documentation, lint, and distribution targets |
| `gcc` | C11 compilation and linking |
| `yasm` | x86-64 assembly compilation |
| `cppcheck` | Static analysis |
| `valgrind` | Helgrind race detection |
| `pthread` | Multithreaded tests and benchmarks |
| `bignum-core` | Fixed-capacity `bignum_t` definition |
| `benchmark-framework` | Generic deterministic ST/MT benchmark lifecycle |

## API

The public API is declared in `include/bignum_mod_sub.h`:

```c
typedef enum bignum_mod_sub_status {
    BIGNUM_MOD_SUB_SUCCESS = 0,
    BIGNUM_MOD_SUB_ERROR_NULL_ARG = -1,
    BIGNUM_MOD_SUB_ERROR_LENGTH = -2,
    BIGNUM_MOD_SUB_ERROR_MODULUS_ZERO = -3,
    BIGNUM_MOD_SUB_ERROR_OPERAND_RANGE = -4
} bignum_mod_sub_status_t;

bignum_mod_sub_status_t bignum_mod_sub(
    bignum_t *result,
    const bignum_t *a,
    const bignum_t *b,
    const bignum_t *modulus);
```

### Contract

| Condition | Return value | Destination result |
|---|---|---|
| Any required pointer is NULL | `BIGNUM_MOD_SUB_ERROR_NULL_ARG` | Unchanged and not dereferenced |
| Any input `len` exceeds `BIGNUM_CAPACITY` | `BIGNUM_MOD_SUB_ERROR_LENGTH` | Unchanged |
| Logical modulus is zero | `BIGNUM_MOD_SUB_ERROR_MODULUS_ZERO` | Unchanged |
| `a >= modulus` or `b >= modulus` | `BIGNUM_MOD_SUB_ERROR_OPERAND_RANGE` | Unchanged |
| Valid reduced residues and non-zero modulus | `BIGNUM_MOD_SUB_SUCCESS` | Normalized result equal to `(a - b) mod modulus` |

Inputs are read-only unless an input is also the destination. The implementation is thread-safe for independent objects and does not allocate heap memory. The worst-case complexity is `O(BIGNUM_CAPACITY)` time and `O(BIGNUM_CAPACITY)` private space.

Example:

```c
#include "bignum_mod_sub.h"

bignum_mod_sub_status_t subtract_residues(
    bignum_t *result,
    const bignum_t *left,
    const bignum_t *right,
    const bignum_t *modulus)
{
    return bignum_mod_sub(result, left, right, modulus);
}
```

## Build and test

Build C11 or ASM production objects without modifying the frozen Makefile:

```bash
make build CONFIG=release USE_ASM=no   # C11 reference
make build CONFIG=release USE_ASM=yes  # x86-64 YASM production path
```

Run all deterministic, randomized, multithreaded, and adapter tests:

```bash
make clean
make test CONFIG=debug USE_ASM=no
make clean
make test CONFIG=debug USE_ASM=yes
```

The expected summary is:

```text
=== Summary: 0 / 3 failed ===
```

Run sanitizer and race checks:

```bash
make clean
make test_sanitize SAN=address CONFIG=debug USE_ASM=yes
make clean
make test_sanitize SAN=undefined CONFIG=debug USE_ASM=yes
make clean
make test_helgrind CONFIG=debug USE_ASM=yes
```

| Test artifact | Scope |
|---|---|
| `tests/test_bignum_mod_sub.c` | Contract, boundary, aliasing, dirty-tail, and 20,000 randomized oracle comparisons |
| `tests/test_bignum_mod_sub_mt.c` | Four-thread independent-object regression test |
| `tests/benchmark_adapter/test_bignum_mod_sub_benchmark_adapter.c` | Framework workload validation, deterministic initialization, callback operation, and checksum |

## Benchmarks

The benchmark entry points are:

```text
bin/bench_bignum_mod_sub
bin/bench_bignum_mod_sub_mt
```

The framework accepts the generic transport fields below. The project adapter accepts `operation_kind=sub-basic` and generates valid reduced residues for the modular subtraction callback.

```bash
./bin/bench_bignum_mod_sub \
  --input-kind mixed --operation-kind sub-basic \
  --measure-mode kernel-only --size-profile half \
  --capacity-profile normal --iterations 1000000 \
  --warmup 10000 --data-count 4096 --seed 123456789
```

```bash
./bin/bench_bignum_mod_sub_mt \
  --threads 2 --total-iterations 2000000 \
  --input-kind mixed --operation-kind sub-basic \
  --measure-mode kernel-only --size-profile half \
  --capacity-profile normal --warmup 10000 \
  --data-count 4096 --seed 123456789
```

A successful run prints a machine-readable line immediately before `Benchmark finished.`:

```text
benchmark=bignum_mod_sub_st ... elapsed_seconds=<seconds> ns_per_call=<nanoseconds>
Benchmark finished.
```

The MT runner uses `benchmark=bignum_mod_sub_mt`. Keep the seed, profiles, iteration count, thread count, and measurement mode constant when comparing C11 and ASM.

| Profile | Meaning |
|---|---|
| `zero` | Both operands are zero |
| `nonzero` | Deterministic non-zero reduced residues |
| `mixed` | Alternating zero and non-zero records |
| `one`, `quarter`, `half`, `variable` | Logical operand-length profiles |
| `near-capacity` | Valid records close to the fixed capacity boundary |

## Documentation and quality gates

The public header and source comments use English-only Doxygen documentation. The project keeps `Makefile` and CI configuration unchanged. Quality review covers API contract, transactional error behavior, integer overflow handling, ABI compliance, aliasing, normalization, randomized parity, sanitizers, Helgrind, benchmark protocol, JSON profile validity, and distribution reproducibility.

Generate documentation and the distribution archive with:

```bash
make docs
make lint
make dist CONFIG=release USE_ASM=yes
```
