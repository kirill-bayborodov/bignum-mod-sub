# bignum_mod_sub standard benchmark profile

The standard matrix provides a compact deterministic regression set for `bignum_mod_sub`. It covers zero and non-zero inputs, multiple logical operand lengths, both timing modes, and the near-capacity boundary.

| Field | Values used |
|---|---|
| `input_kind` | `zero`, `nonzero`, `mixed` |
| `operation_kind` | `sub-basic` |
| `measure_mode` | `end-to-end`, `kernel-only` |
| `size_profile` | `one`, `quarter`, `half`, `variable`, `near-capacity` |
| `capacity_profile` | `normal`, `near-capacity` |

All records are valid reduced residues with a non-zero modulus. Use identical seed and framework parameters for C11 and ASM comparisons.
