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
| ST, 200,000 calls | 84.270 ns/call | 50.348 ns/call | ASM 1.67x faster |
| MT, 2 workers, 400,000 total calls | 70.965 ns/call | 55.806 ns/call | ASM 1.27x faster |

The benchmark adapter creates valid reduced residues and uses the public `benchmark-framework` distribution under `libs/benchmark-framework/dist`.

## Documentation and repository checks

README, public headers, adapter documentation, profile documentation, design notes, and Doxygen comments are English-only and describe modular subtraction rather than template or shift operations. JSON profiles use the supported `sub-basic` operation kind. Doxygen, lint, JSON parsing, diff checks, and distribution generation passed. No files under `Makefile` or `.github/` were changed.

## Conclusion

The module satisfies the requested implementation, testing, performance, benchmark integration, documentation, and distribution gates. The repository is ready for commit, CI validation, and release.
