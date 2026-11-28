# Results summary

Wall time and peak RSS, averaged over the runs in `results/timing.csv`.

| program | time native (s) | time ASan (s) | slowdown | memory native (MB) | memory ASan (MB) | memory ratio |
|---|---|---|---|---|---|---|
| loop | 0.20 ± 0.00 | 0.22 ± 0.00 | +8% | 11.7 ± 0.1 | 11.8 ± 0.0 | 1.01x |
| matrix | 0.25 ± 0.01 | 0.46 ± 0.02 | +85% | 24.6 ± 0.0 | 28.0 ± 0.0 | 1.14x |
| sort | 0.12 ± 0.01 | 0.15 ± 0.01 | +25% | 11.8 ± 0.1 | 13.7 ± 0.1 | 1.17x |

**Average slowdown: +39%** (paper: 73%).
**Average memory ratio: 1.10x** (paper: 3.37x).

## Heap-churn experiment (Claim 2)

`heap` allocates, touches and frees three 32 MB blocks, so a large
part of the freed memory stays in ASan's quarantine and the shadow
for the touched pages becomes resident.

| run | native RSS (MB) | ASan RSS (MB) | ratio |
|---|---|---|---|
| 1 | 33.4 | 113.3 | 3.39x |
| 2 | 33.4 | 113.0 | 3.38x |
| 3 | 33.4 | 113.2 | 3.39x |
| 4 | 33.4 | 113.2 | 3.39x |
| 5 | 33.4 | 113.2 | 3.39x |
| 6 | 33.4 | 113.2 | 3.39x |
| 7 | 33.4 | 113.3 | 3.39x |

Mean ratio: **3.39x** (paper: 3.37x).

## Stack memory (VmStk)

| mode | VmStk (kB) |
|---|---|
| native | 132 |
| ASan | 132 |

Change: +0 kB (+0.0%).

## Notes

- ASan binaries run with `ASAN_OPTIONS=detect_leaks=0`.
- One warm-up run per configuration is discarded before the measured runs.
- These are micro-benchmarks, not SPEC CPU2006: absolute numbers are not comparable,
  only the direction and the order of magnitude.
