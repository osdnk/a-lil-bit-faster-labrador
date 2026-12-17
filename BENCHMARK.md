# Benchmark: upstream c1ae0e6 vs this repository

Refs: main = lazer-crypto/labrador c1ae0e6, this repo = ec0e465 (the main branch here)

CPU 2 (taskset), 5 rounds interleaved over refs and compilers, harness min of 3 reps per run; min and median over rounds. Wall time of this run: 1685 s.

## Fingerprints

All fingerprints of every ref and compiler match baseline_fp.txt.

## gcc

| config | main prove min (med) | main verify min (med) | this repo prove min (med) | this repo verify min (med) | main/this repo prove | main/this repo verify |
|---|---|---|---|---|---|---|
| r=1 len=65536 ncnst=2 zk=0 | 3.1254 (3.1414) | 1.5831 (1.6002) | 0.6894 (0.6923) | 0.3090 (0.3093) | 4.53x | 5.12x |
| LDR r=1 len=65536 ncnst=2 | 3.7475 (3.7618) | 3.1228 (3.1405) | 1.1882 (1.1893) | 0.7403 (0.7415) | 3.15x | 4.22x |
| r=1 len=16384 ncnst=2 zk=0 | 0.9748 (0.9783) | 0.5550 (0.5584) | 0.2773 (0.2811) | 0.1439 (0.1450) | 3.52x | 3.86x |
| r=5 len=10000 ncnst=2 zk=0 | 2.6120 (2.6147) | 1.2961 (1.3016) | 0.6691 (0.6721) | 0.3141 (0.3143) | 3.90x | 4.13x |
| r=1 len=1024 ncnst=2 zk=0 | 0.1143 (0.1146) | 0.0920 (0.0922) | 0.0546 (0.0549) | 0.0325 (0.0326) | 2.09x | 2.83x |
| r=5 len=1000 ncnst=5 zk=0 | 0.4819 (0.4838) | 0.3496 (0.3524) | 0.1809 (0.1845) | 0.1162 (0.1166) | 2.66x | 3.01x |
| r=20 len=1000 ncnst=5 zk=0 | 1.7738 (1.7817) | 1.0499 (1.0575) | 0.5021 (0.5059) | 0.2750 (0.2756) | 3.53x | 3.82x |
| r=2 len=2000 ncnst=5 zk=0 | 0.3459 (0.3474) | 0.2751 (0.2763) | 0.1411 (0.1415) | 0.0955 (0.0959) | 2.45x | 2.88x |
| r=1 len=4096 ncnst=2 zk=0 | 0.2638 (0.2644) | 0.1932 (0.1940) | 0.1024 (0.1031) | 0.0634 (0.0636) | 2.58x | 3.05x |
| r=2 len=4096 ncnst=0 zk=0 | 0.4942 (0.4957) | 0.2952 (0.2964) | 0.1959 (0.1976) | 0.1117 (0.1120) | 2.52x | 2.64x |
| r=1 len=1024 ncnst=2 zk=1 | 0.8356 (0.8367) | 0.3906 (0.3916) | 0.3378 (0.3385) | 0.1459 (0.1470) | 2.47x | 2.68x |
| r=5 len=2000 ncnst=2 zk=1 | 1.3956 (1.4004) | 0.7221 (0.7232) | 0.4913 (0.4929) | 0.2408 (0.2416) | 2.84x | 3.00x |
| LDR r=1 len=4096 ncnst=2 | 0.1845 (0.1856) | 0.1558 (0.1561) | 0.0696 (0.0698) | 0.0466 (0.0467) | 2.65x | 3.34x |
| LDR r=5 len=2000 ncnst=5 | 0.6831 (0.6860) | 0.5863 (0.5871) | 0.2797 (0.2807) | 0.1776 (0.1787) | 2.44x | 3.30x |

## clang

| config | main prove min (med) | main verify min (med) | this repo prove min (med) | this repo verify min (med) | main/this repo prove | main/this repo verify |
|---|---|---|---|---|---|---|
| r=1 len=65536 ncnst=2 zk=0 | 2.9814 (2.9876) | 1.5027 (1.5149) | 0.6728 (0.6744) | 0.3010 (0.3018) | 4.43x | 4.99x |
| LDR r=1 len=65536 ncnst=2 | 3.7146 (3.7175) | 3.0959 (3.0988) | 1.1528 (1.1582) | 0.7217 (0.7225) | 3.22x | 4.29x |
| r=1 len=16384 ncnst=2 zk=0 | 0.9163 (0.9200) | 0.5235 (0.5263) | 0.2673 (0.2693) | 0.1389 (0.1398) | 3.43x | 3.77x |
| r=5 len=10000 ncnst=2 zk=0 | 2.4959 (2.5146) | 1.2276 (1.2343) | 0.6474 (0.6495) | 0.3052 (0.3060) | 3.86x | 4.02x |
| r=1 len=1024 ncnst=2 zk=0 | 0.1072 (0.1077) | 0.0875 (0.0882) | 0.0520 (0.0533) | 0.0312 (0.0314) | 2.06x | 2.80x |
| r=5 len=1000 ncnst=5 zk=0 | 0.4574 (0.4581) | 0.3300 (0.3333) | 0.1783 (0.1804) | 0.1125 (0.1138) | 2.57x | 2.93x |
| r=20 len=1000 ncnst=5 zk=0 | 1.6991 (1.7093) | 1.0050 (1.0084) | 0.4901 (0.4945) | 0.2693 (0.2712) | 3.47x | 3.73x |
| r=2 len=2000 ncnst=5 zk=0 | 0.3262 (0.3273) | 0.2609 (0.2617) | 0.1366 (0.1382) | 0.0927 (0.0936) | 2.39x | 2.81x |
| r=1 len=4096 ncnst=2 zk=0 | 0.2481 (0.2494) | 0.1823 (0.1827) | 0.0988 (0.0997) | 0.0610 (0.0612) | 2.51x | 2.99x |
| r=2 len=4096 ncnst=0 zk=0 | 0.4639 (0.4661) | 0.2766 (0.2783) | 0.1881 (0.1905) | 0.1070 (0.1081) | 2.47x | 2.59x |
| r=1 len=1024 ncnst=2 zk=1 | 0.7681 (0.7720) | 0.3637 (0.3654) | 0.3247 (0.3267) | 0.1407 (0.1417) | 2.37x | 2.58x |
| r=5 len=2000 ncnst=2 zk=1 | 1.3038 (1.3052) | 0.6734 (0.6791) | 0.4762 (0.4771) | 0.2325 (0.2343) | 2.74x | 2.90x |
| LDR r=1 len=4096 ncnst=2 | 0.1789 (0.1797) | 0.1512 (0.1519) | 0.0674 (0.0676) | 0.0454 (0.0456) | 2.65x | 3.33x |
| LDR r=5 len=2000 ncnst=5 | 0.6617 (0.6623) | 0.5649 (0.5658) | 0.2731 (0.2748) | 0.1734 (0.1735) | 2.42x | 3.26x |

## Page faults and peak RSS (separate single-rep runs)

| compiler | ref | config | page faults | peak RSS (MB) |
|---|---|---|---|---|
| gcc | main | big | 1478037 | 2495 |
| clang | main | big | 1478039 | 2495 |
| gcc | this repo | big | 202457 | 1730 |
| clang | this repo | big | 202194 | 1731 |
| gcc | main | ldrbig | 2196641 | 3384 |
| clang | main | ldrbig | 2196654 | 3384 |
| gcc | this repo | ldrbig | 189454 | 2641 |
| clang | this repo | ldrbig | 189459 | 2641 |


## Setup

One pinned core (`taskset -c 2`) of an Intel i7-11850H (Tiger Lake, 8 cores,
2.5 GHz base), 62 GB RAM, Linux 6.17, gcc 13.3 and clang 23, flags
`-O3 -march=native -flto=auto -ffast-math -fwrapv -DNDEBUG`. No threads in
either build. The machine was otherwise idle.

Each configuration ran as `bench/fp.c` with 3 repetitions per invocation
(the harness reports the minimum); the five rounds interleave the two refs
and two compilers so slow drift affects both sides equally. The table shows
the minimum and, in brackets, the median over the five rounds.

`r=.. len=..` rows are the full recursive proof (`pack_prove` /
`pack_verify`) with `ncnst` random dot-product constraints; `zk=1` includes
the LNP-Lite zero-knowledge round. `LDR` rows are a single Labrador round
(`ldr_prove` / `ldr_reduce`). `len` is the number of degree-256 polynomials
per witness vector, `r` the number of vectors; the modulus is 38 bits.

To reproduce: `sh bench/build.sh <repo> <bin>` for each ref, then
`taskset -c <cpu> <bin> full 3` (or `big`, `ldrbig`, `quick`). `fp=` must
match `bench/baseline_fp.txt`.
