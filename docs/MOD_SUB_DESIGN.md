# bignum-mod-sub design

## Contract

The operation accepts reduced unsigned operands `a` and `b` and a non-zero modulus. It returns `(a - b) mod modulus` in `result`. Inputs may contain non-zero physical words above their logical lengths; those words are ignored. The destination is unchanged for every rejected precondition.

## Algorithm

The implementation first validates pointers and logical lengths, normalizes the three inputs locally, rejects a zero modulus, and compares both operands with the modulus. If `a >= b`, it copies `a` to private workspace and performs one multi-word subtraction. Otherwise it copies the modulus, subtracts `b`, and adds `a`. The candidate is normalized and copied to the caller-owned result only after successful completion.

The ASM implementation uses a bounded stack candidate of `BIGNUM_CAPACITY + 1` words. Borrow is materialized in a register before loop-control instructions that modify flags. This is required because `inc`, `cmp`, and address-selection branches are not allowed to silently alter the incoming borrow used by `sbb`.

## Representation and ABI

`bignum-core` defines a fixed array of `BIGNUM_CAPACITY` little-endian 64-bit words followed by `len`. The C11 reference contains a compile-time `offsetof` assertion for this layout. The ASM entry point receives `result`, `a`, `b`, and `modulus` in `rdi`, `rsi`, `rdx`, and `rcx`, respectively, and returns a named status in `rax` under the System V AMD64 ABI. No external calls are made by the ASM routine.

## Safety properties

The arithmetic workspace is private and bounded. Exact destination aliasing is safe because all source words are read before publication. Error paths leave the destination untouched. The operation has no global mutable state and is safe for independent objects in concurrent callers.
