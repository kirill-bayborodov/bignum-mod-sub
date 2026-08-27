# bignum_mod_sub full benchmark profile

This matrix measures the `bignum_mod_sub` callback across zero, non-zero, mixed, logical-length, and near-capacity records. Every profile uses `operation_kind=sub-basic`, which maps to the four-operand `(a - b) mod modulus` API.

| Axis | Supported values | Meaning |
|---|---|---|
| `input_kind` | `zero`, `nonzero`, `mixed` | Deterministic operand population |
| `operation_kind` | `sub-basic` | Modular subtraction callback |
| `measure_mode` | `end-to-end`, `kernel-only` | Timing boundary selected by the framework |
| `size_profile` | `one`, `quarter`, `half`, `variable`, `near-capacity` | Logical bignum length |
| `capacity_profile` | `normal`, `near-capacity` | Fixed-capacity boundary scenario |

The framework seed, data count, warm-up, iteration count, and profile identifier must remain constant when comparing C11 and ASM. The adapter constructs a non-zero maximum modulus and reduced operands, so successful samples do not mix validation failures into performance measurements.

Run the matrix with:

```bash
make bench_matrix CONFIG=release USE_ASM=yes \
  BENCH_MATRIX_REPETITIONS=7 \
  BENCH_MATRIX_ITERATIONS=200000000 \
  BENCH_MATRIX_MT_TOTAL_ITERATIONS=320000000
```
