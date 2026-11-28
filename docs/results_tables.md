# Results Tables

All numbers are mean ± standard deviation over seven measured runs, after one discarded
warm-up run per configuration.

## 1. C1 runtime and C2 memory on the three kernels

| Benchmark | Native time (s) | ASan time (s) | Slowdown | Native RSS (MB) | ASan RSS (MB) | Memory ratio |
|---|---|---|---|---|---|---|
| loop | 0.20 ± 0.00 | 0.22 ± 0.00 | +8% | 11.7 ± 0.1 | 11.8 ± 0.1 | 1.01x |
| matrix | 0.25 ± 0.01 | 0.46 ± 0.02 | +85% | 24.6 ± 0.0 | 28.0 ± 0.0 | 1.14x |
| sort | 0.12 ± 0.01 | 0.15 ± 0.01 | +25% | 11.8 ± 0.1 | 13.7 ± 0.1 | 1.17x |
| **Average** | | | **+39%** | | | **1.10x** |

## 2. C2 on a heap-churn workload

`heap` allocates, touches and frees three 32 MB blocks, so the freed memory stays in
ASan's quarantine and the shadow of the touched pages becomes resident.

| Run | Native RSS (MB) | ASan RSS (MB) | Ratio |
|---|---|---|---|
| 1 | 33.4 | 113.3 | 3.39x |
| 2 | 33.4 | 113.0 | 3.38x |
| 3 | 33.4 | 113.2 | 3.39x |
| 4 | 33.4 | 113.2 | 3.39x |
| 5 | 33.4 | 113.2 | 3.39x |
| 6 | 33.4 | 113.2 | 3.39x |
| 7 | 33.4 | 113.3 | 3.39x |
| **Mean** | 33.4 | 113.2 | **3.39x** |

## 3. C3 stack memory

| Mode | VmStk | Change |
|---|---|---|
| Native | 132 kB | — |
| ASan | 132 kB | +0.0% |

## 4. Summary against the paper

| Claim | Paper | Ours | Note |
|---|---|---|---|
| C1 runtime | 73% | +39% | Micro-benchmarks; `loop` is compute-bound and dilutes the average |
| C2 memory | 3.37x (VmPeak) | 3.39x (RSS) | Heap-churn workload; different counter, same order |
| C3 stack | largely unaffected | 0% | Consistent |
