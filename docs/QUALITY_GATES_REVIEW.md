# bignum-mod-sub Quality Gates review

## Scope

The review covers the public C11 API, reference implementation, x86-64 YASM implementation, tests, benchmark-framework adapter, JSON profiles, documentation, and distribution artifact. The frozen Makefile and CI configuration were not modified.

## API and correctness

The API computes `(a - b) mod modulus` for reduced residues. It rejects NULL pointers, lengths greater than `BIGNUM_CAPACITY`, a zero logical modulus, and operands that are not strictly smaller than the modulus. The destination is unchanged on every error. Exact result aliasing with an input is supported. Successful results are normalized.

The C11 and ASM implementations both use a private candidate and publish only after validation and arithmetic complete. The ASM implementation uses System V AMD64 argument registers, makes no external calls, and preserves borrow explicitly across instructions that modify flags.

## Test evidence

| Check | Result |
|---|---|
| C11 deterministic and randomized tests | PASS; 20,000 oracle trials |
| ASM parity tests | PASS; same deterministic and randomized suite |
| Multithreaded regression | PASS; four independent pthread workers |
| Benchmark adapter smoke test | PASS |
| AddressSanitizer | PASS; zero reported issues |
| UndefinedBehaviorSanitizer | PASS; zero reported issues |
| Helgrind | PASS; no races detected |
| C11 line coverage | 95.00% of 60 lines |
| C11 branch coverage | 92.31% executed; 75.00% taken at least once |
| Benchmark matrix smoke | PASS; 24 profile/mode groups |
| Distribution runner | PASS |

The C11 line coverage exceeds the required 90% threshold. The randomized suite exercises direct subtraction, wrapped subtraction, multi-word borrow/carry propagation, normalization, aliases, dirty physical tails, and invalid contracts.

## Benchmark evidence

A controlled kernel-only run used the same seed, profiles, data count, and iteration counts for both implementations:

| Mode | C11 | ASM | Relative result |
|---|---:|---:|---:|
| ST, 200,000 calls | 86.069 ns/call | 47.826 ns/call | ASM 1.80x faster |
| MT, 2 workers, 400,000 total calls | 46.266 ns/call | 44.382 ns/call | ASM 1.04x faster |

The benchmark adapter creates valid reduced residues and uses the public `benchmark-framework` distribution under `libs/benchmark-framework/dist`.

## Documentation and repository checks

README, public headers, adapter documentation, profile documentation, design notes, and Doxygen comments are English-only and describe modular subtraction rather than template or shift operations. JSON profiles use the supported `sub-basic` operation kind. Doxygen, lint, JSON parsing, diff checks, and distribution generation passed. No files under `Makefile` or `.github/` were changed.

## Review findings and disposition

The first review correctly highlighted the general risk of losing CF across `sbb` loop-control instructions. The implementation already materialized borrow for those loops; the follow-up hardening keeps that invariant explicit. The reported `compare_ab` infinite loop is not present: the loop decrements `r10` before each equal-word comparison and therefore terminates. The reported range-loop concern is also intentional: equality at the final word means an operand equals the modulus and must return `BIGNUM_MOD_SUB_ERROR_OPERAND_RANGE`.

The second review's unused `BORROW` observation was valid and the symbol was removed. `FRAME_SIZE` is now computed from the candidate offset and rounded to a 16-byte boundary. The wrapped addition now uses `ADC` while using `DEC`/`JNZ` loop control that preserves CF. The trim loops were micro-optimized by keeping the zero-length guard outside the loop and explicitly restoring the logical length when a non-zero top word is found; a regression run caught and fixed the intermediate underflow/length-restoration issue. Pointer alignment checks were not added because unaligned x86-64 accesses are valid and alignment is not part of the public contract; arbitrary invalid addresses cannot be safely validated by this function. Full-capacity result copying is retained to guarantee deterministic physical tail publication.

## Conclusion

The module satisfies the requested implementation, testing, performance, benchmark integration, documentation, and distribution gates. The repository is ready for commit, CI validation, and release.
