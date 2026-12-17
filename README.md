# a lil bit faster labrador

[lazer-crypto/labrador](https://github.com/lazer-crypto/labrador) at commit
`c1ae0e6` with a set of single-threaded performance changes merged. The prover
and verifier are 2x to 5x faster depending on the instance, peak memory is
20-30% lower, and every proof is bit-identical to upstream.

The changes were submitted upstream as pull requests
[#3](https://github.com/lazer-crypto/labrador/pull/3)
[#4](https://github.com/lazer-crypto/labrador/pull/4)
[#5](https://github.com/lazer-crypto/labrador/pull/5)
[#6](https://github.com/lazer-crypto/labrador/pull/6)
[#7](https://github.com/lazer-crypto/labrador/pull/7)
[#8](https://github.com/lazer-crypto/labrador/pull/8)
[#9](https://github.com/lazer-crypto/labrador/pull/9)
[#10](https://github.com/lazer-crypto/labrador/pull/10)
[#11](https://github.com/lazer-crypto/labrador/pull/11).
This repository is their union, plus a few changes that were not submitted
separately (JL matrices generated on the fly, Labrador lifts in one sweep,
the linear-garbage check in one sweep). See [BENCHMARK.md](BENCHMARK.md) for
the full measurements and [CHANGES.md](CHANGES.md) for what each change does.

Same build requirements as upstream: AVX-512 (VNNI is used), gcc or clang,
`make`. Same API, same proof format, same parameters.

## Benchmark

One pinned core of an i7-11850H (Tiger Lake, 2.5 GHz), gcc 13.3,
`-O3 -march=native`, no threads anywhere. Minimum over 5 interleaved rounds
of 3 repetitions each. `pack` is the full recursive proof (`pack_prove` /
`pack_verify`); `LDR` is one Labrador round. `len` is the number of
polynomials (degree 256, 38-bit modulus) per witness vector, `r` the number
of vectors. Times in seconds, prove / verify.

| instance | upstream | this repo | speedup |
|---|---|---|---|
| pack r=1 len=65536 (16.7M coefficients) | 3.125 / 1.583 | 0.689 / 0.309 | 4.5x / 5.1x |
| pack r=5 len=10000 | 2.612 / 1.296 | 0.669 / 0.314 | 3.9x / 4.1x |
| pack r=20 len=1000 | 1.774 / 1.050 | 0.502 / 0.275 | 3.5x / 3.8x |
| pack r=1 len=16384 | 0.975 / 0.555 | 0.277 / 0.144 | 3.5x / 3.9x |
| pack r=1 len=4096 | 0.264 / 0.193 | 0.102 / 0.063 | 2.6x / 3.1x |
| pack r=1 len=1024 | 0.114 / 0.092 | 0.055 / 0.033 | 2.1x / 2.8x |
| pack zk r=5 len=2000 | 1.396 / 0.722 | 0.491 / 0.241 | 2.8x / 3.0x |
| pack zk r=1 len=1024 | 0.836 / 0.391 | 0.338 / 0.146 | 2.5x / 2.7x |
| LDR r=1 len=65536 | 3.748 / 3.123 | 1.188 / 0.740 | 3.2x / 4.2x |
| LDR r=5 len=2000 | 0.683 / 0.586 | 0.280 / 0.178 | 2.4x / 3.3x |

Peak RSS for pack r=1 len=65536: 2495 MB to 1730 MB. For LDR r=1 len=65536:
3384 MB to 2641 MB. Page faults drop about 7x and 11x.

Clang 23 gives the same picture within a few percent (tables in
BENCHMARK.md).

## Correctness

`bench/fp.c` replaces `randombytes` by a fixed SHAKE stream and hashes every
prover message of every round plus the final witness. The fingerprints of all
15 configurations above (zk included) match upstream at LOGQ = 38, and 8
configurations each match at LOGQ = 32 and 36. To check:

```
sh bench/check.sh . full          # LOGQ 38, all configurations
LOGQ=32 sh bench/check.sh . full  # or 36
```

The upstream test programs (`test_proofsystem`, `test_labrador_tail`,
`test_lnp`, `test_pack`) pass. Each change had an adversarial review by a
second model before merging; all findings were fixed.

Three bugs in upstream were found along the way and are fixed here. Each is
described in CHANGES.md: an int32 overflow in `polyvec_sprod_pointwise`
reachable from the verifier with a crafted witness, an unrefreshed sum in the
tail verifier that can leave the CRT range, and several unsound width
bookkeeping entries that defensive refreshes happened to mask.

## Status

Research code, same caveat as upstream. The upstream PRs are open; this
repository exists so the combined result can be used and measured before they
land. The commit history is upstream's plus one commit per change, so
`git log c1ae0e6..` is the change list.
