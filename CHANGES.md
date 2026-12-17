# Changes relative to upstream `c1ae0e6`

Each entry names the upstream pull request, or notes that the change was only
merged here. Stand-alone speedups are prove / verify on one core versus
upstream, taken from the per-branch measurements; they do not add up to the
integrated figure because each removed bottleneck makes the others a larger
share. All changes keep every prover message and the final witness
bit-identical to upstream.

## Constraint aggregation ([#3](https://github.com/lazer-crypto/labrador/pull/3))

Stand-alone: pack 65536 1.97x / 2.82x, pack r=20 2.14x / 2.70x.

- Each input constraint is folded into the final constraint once, with an
  unreduced combined challenge (l1 ≤ 2^38.5, so every product stays below
  2^75.5). The LIFTS full-length intermediate phis are no longer zeroed,
  refreshed and multiplied in.
- The final constraint is built one 32-polx tile at a time. Each tile receives
  every Rq, Zq and JL contribution while it sits in L2 and is refreshed once.
- Defensive refreshes are replaced by width guards that refresh only what an
  increment would overflow.
- `polxvec_collaps_add_extension` rewritten: upstream's version did not add to
  its output and reduced only after `deg` products.
- Width audit: compares exact CRT magnitudes with tracked widths at every CRT
  point. Fixes unsound widths for digit monomials, integer-division witnesses,
  `polx_monomial`, the pairwise and interleaved NTT, `polxvec_reconstruct`,
  the JL challenge and the lnp vectors. Upstream's defensive refreshes masked
  these.
- `ldr_tail_check_system` summed uniform times non-centred terms without a
  refresh; the worst case leaves the CRT range (about 1e-6 per verification).
  Fixed.

## JL collapse ([#4](https://github.com/lazer-crypto/labrador/pull/4))

Stand-alone: LDR 65536 1.51x / 1.59x.

- `jl_aggregate_mat` collapses jlmat1 and jlmat2 for up to LIFTS challenge
  vectors per pass over the matrices. Accumulators stay in registers; mat1 and
  mat2 sum into one int64 row (|sum| < 2^46). The σ₋₁ conversion and the
  centred reduction mod q happen in int64, so the refreshes after the collapse
  are dropped.
- `jlproj_add64` prefetches 4 KB ahead; `jl_project` was DRAM-latency bound.

## Allocation ([#5](https://github.com/lazer-crypto/labrador/pull/5))

Stand-alone: pack 65536 1.12x / 1.19x, LDR 65536 1.18x / 1.22x.

- `_malloc`, `_aligned_alloc` and `_aligned_calloc` serve sizes of 2 MB or
  more 2 MB-aligned with `MADV_HUGEPAGE`. Page faults on pack 65536 drop from
  1.48M to 0.2M.
- `polxvec_init` / `polxvec_free` keep freed buffers of 2 MB or more in a
  bounded cache (at most 16 buffers, at most 4x the bytes in use). The cache
  is process-global state like `comkey`, so it is not thread-safe.

## Pairwise garbage ([#6](https://github.com/lazer-crypto/labrador/pull/6))

Stand-alone: pack 65536 1.15x prove.

- `polxvec_sprod_pairs` computes every pair of inner products for the
  quadratic and linear garbage and for `commit()` in one pass per prime, in
  2x6 tiles of `vpdpwssd`, instead of streaming the witness about r times.
- Packed inputs have |x| ≤ p/2+16 and accumulators are reduced every 16-67
  steps depending on p, so the bounds are worst-case, not probabilistic.

## CRT conversion ([#7](https://github.com/lazer-crypto/labrador/pull/7))

Stand-alone: pack 65536 1.06x / 1.05x; refresh 1.27x per polx.

- The CRT's t_i scaling is folded into the last inverse-NTT level and the
  Montgomery scaling of `polxvec_frompolyvec` into the NTT load.
- `polz_frompolx` and `polzvec_frompolxvec` use an explicit VNNI CRT. The raw
  output stays bit-identical because it is hashed into the transcript, which
  means reproducing upstream's non-canonical v+q for small v through an exact
  fallback path.
- `polxvec_refresh` runs invNTT, CRT, residues and NTT for one polx at a time
  in a 3 KB buffer. decompose, bindec and the iszero checks use a centred CRT.

## JL multipart ([#8](https://github.com/lazer-crypto/labrador/pull/8), on #4)

Stand-alone over #4: round-1 JL projections 94-99 ms to 55-70 ms.

- `jl_project_multi` projects all witness parts in one pass over the JL
  matrices; nibble indices are extracted once per 2 KB block and shared.
- In `ldd_prove` the collapsed-JL times witness products are accumulated over
  32-polynomial column blocks so they stay in L2.

## LNP round ([#9](https://github.com/lazer-crypto/labrador/pull/9), on #4)

Stand-alone: zk 1024 1.33x / 1.35x; LNP prover 384 ms to 229 ms at len 1024.

- z1 = y1 + c·(s̃, ṽ) is computed exactly in int32 as a sparse product of c
  with the int16 witness, checked per challenge (‖c‖₁·2^15 ≤ INT32_MAX), with
  a fallback to the polx path.
- z2 drops its refresh / topolxvec / frompolxvec round trip; redundant
  refreshes removed.
- About 60% of each aggregated Zq constraint is zeros; nonzero-run views skip
  them in the refreshes, the h_i evaluation and the products into the final
  constraint.
- `gaussian_i32` tests 8 samples at a time with AVX-512, 22.1 to 14.6 ns per
  sample, bit-identical and consuming randomness in the original order.

## NTT ([#10](https://github.com/lazer-crypto/labrador/pull/10), on #7)

Stand-alone: pack 1.10x / 1.10x; refresh 1.48x per polx together with #7.

- `poly_ntt2` and `poly_ntt_scale2` transform two polynomials with independent
  primes per call, giving the core two dependency chains.
- `poly_invntt_crt` / `poly_invntt_crt2` (N = 256 only) keep the middle levels
  in [0, 2p) with Shoup multiplications and fold t_i·R⁻⁸ into the last level;
  the residues equal the old ones. 300 to 198 cycles per transform.

## Exact scalar products ([#11](https://github.com/lazer-crypto/labrador/pull/11), on #6)

Speed-neutral; fixes a wrong result in upstream.

- `polyvec_sprod_pointwise` sized its int32 chunk with a random-walk bound,
  then a Montgomery step that wraps once |z| > 1.896e9. 128 ternary
  polynomials whose p=7681 NTT value at coefficient 0 is at least 3900 make
  upstream return a wrong ⟨s, s⟩ (lane 0 is −1650 instead of 2438 mod p).
  These are prover-shaped inputs and `verify()` evaluates this kernel on the
  prover's final witness. `polyvec_sprod_extension` had the same problem.
- Every operand is reduced on load with one `vpermw` and the int32 lanes are
  reduced every 3 `vpdpwssd` steps (2^27 + p + 3·2·8705·32768 < 2^31), so the
  result is exact for every int16 input.

## JL matrices on the fly (not submitted; on #8)

LDR 65536 peak RSS 3.50 GB to 2.45 GB; verify about 120 ms faster.

- The JL matrices are an AES-128-CTR stream whose counter is the byte offset
  / 16, so any column can be regenerated from the key schedule.
  `jl_sample_stream` keeps only the key schedule; `jl_project_stream`,
  `jl_project_multi_stream` and `jl_aggregate_mat_stream` regenerate each
  column or 16-polynomial block into L1/L2 before consuming it. Same bytes in
  the same order, so outputs are bit-identical.
- Used by Labrador, the tail and Labradoodle. lnp and orthus keep the stored
  API.

## Labrador lifts in the coefficient domain (not submitted)

LDR 65536 prove 1.38 s to 1.18 s on top of everything else.

- The prover must reproduce upstream's raw lift integers byte for byte. The
  canonical value depends only on the value mod q, so it is computed exactly
  in the coefficient domain: the collapsed JL row is written as polz without
  a forward NTT, the rank-1 linear parts of the Zq constraints are CRT'd to
  [0, q) once and added per lift with an exact Shoup multiplication (AVX-512
  IFMA radix 2^52, scalar 2^64 otherwise), then centred. Per lift and element
  this replaces two forward NTTs, one inverse NTT and one CRT by one forward
  NTT and a few integer ops.
- Parts that do not fit this route (σ₋₁, integer constraints, ranks other
  than 1) go through the tiled NTT-domain buffer with increment guards.

## Linear-garbage check in one sweep (not submitted; on #3)

About 1-2% of pack 65536.

- `ldd_addcheck_ling` built `phi[0]` in r + 10 full-length passes and
  `lab_addcheck_ling` in four. Both now build it in 32-element tiles with the
  same sequence of operations per element, so widths and refresh counts are
  unchanged.

## Not included

`perf/jl-kernel`, a shorter JL collapse kernel with 32-bit-lane permute
lookups. It measured 1.5-3.5% on LDR and still needs a range guard for
challenges of 42 bits or more, so it stays out.
