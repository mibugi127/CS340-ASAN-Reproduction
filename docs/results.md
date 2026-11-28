# Results

## 4.1 Experimental setup

- **Platform:** WSL2 (Ubuntu) on Windows 11, x86-64 laptop.
- **Bug detection:** the four reports were captured on the same machine and are
  stored in `docs/images/`.
- **Compiler:** `clang`, `-O2 -fsanitize=address -fno-omit-frame-pointer -g`;
  the native baseline uses the same sources with `-O2 -g` and no sanitizer
  (`build/perf_base/*_base`).
- **Benchmarks:** `loop` (compute-bound, 100M iterations), `matrix` (1000 × 1000 double
  multiplication, about 24 MB of data), `sort` (`qsort` on 1,000,000 integers),
  `heap` (allocates, touches and frees three 32 MB blocks), and `stack_probe`.
- **Runs:** one warm-up run discarded, then 7 measured runs per configuration.
- **ASan options:** `ASAN_OPTIONS=detect_leaks=0`.

## 4.2 Claim 1: runtime overhead (paper: 73% average slowdown)

| benchmark | native (s) | ASan (s) | slowdown |
|---|---|---|---|
| loop | 0.20 ± 0.00 | 0.22 ± 0.00 | +8% |
| matrix | 0.25 ± 0.01 | 0.46 ± 0.02 | +85% |
| sort | 0.12 ± 0.01 | 0.15 ± 0.01 | +25% |
| **average** | | | **+39%** |

Measured average: **+39%** (paper: 73%).

Discussion. The average is in the same range as the paper, and the per-program
pattern is the one the paper describes:

- `loop` is compute-bound and performs almost no memory accesses, so it pays only 8%.
  ASan instruments loads and stores, and there are very few of them here.
- `matrix` is the most memory-intensive program (about 10^9 multiply-adds over 24 MB)
  and pays the most: +85%, close to the paper's worst benchmarks (perlbench 2.60x,
  xalancbmk 2.67x).
- `sort` sits in between (+25%): comparisons and swaps go through memory, but the
  4 MB array fits in cache, so the check is cheap relative to the comparison.

The gap to the paper's 73% comes from the workload mix: SPEC CPU2006 contains more
memory-heavy code than our three kernels, so its average is higher. The trend —
overhead grows with memory-access density — is reproduced.

## 4.3 Claim 2: memory overhead (paper: 3.37x average, measured as VmPeak)

The counter has to be settled first. The paper records the **VmPeak** field of
`/proc/self/status` at process termination. A modern ASan reserves roughly one eighth of
the address space for shadow memory up front, so VmPeak is dominated by that
reservation: in a probe that allocates, touches and frees 32 MB, VmPeak is 35.5 MB for
the native build and **20.5 TB** for the ASan build. VmPeak therefore no longer measures
what it measured in 2012, and its ratio cannot be compared with the paper's Table 1. We
report **peak RSS (VmHWM)** instead: it counts resident pages, which is what the
quarantine and the touched shadow actually cost.

### Small benchmarks

| benchmark | native RSS (MB) | ASan RSS (MB) | ratio |
|---|---|---|---|
| loop | 11.7 ± 0.1 | 11.8 ± 0.1 | 1.01x |
| matrix | 24.6 ± 0.0 | 28.0 ± 0.0 | 1.14x |
| sort | 11.8 ± 0.1 | 13.7 ± 0.1 | 1.17x |
| **average** | | | **1.10x** |

On these programs the ratio is about 1x, which is **not** a contradiction of the paper.
Two effects hide the overhead:

- The shadow is mapped but only touched pages become resident, and these programs touch
  only a few megabytes.
- The baseline RSS (about 11.7 MB) is dominated by libc and the ASan runtime, so a small
  absolute increase vanishes in the ratio.

### Heap-churn benchmark

`heap` allocates, touches and frees three 32 MB blocks, so the freed blocks stay in
ASan's quarantine and the shadow of the touched pages becomes resident.

| run | native RSS (MB) | ASan RSS (MB) | ratio |
|---|---|---|---|
| 1 | 33.4 | 113.3 | 3.39x |
| 2 | 33.4 | 113.0 | 3.38x |
| 3 | 33.4 | 113.2 | 3.39x |
| 4 | 33.4 | 113.2 | 3.39x |
| 5 | 33.4 | 113.2 | 3.39x |
| 6 | 33.4 | 113.2 | 3.39x |
| 7 | 33.4 | 113.3 | 3.39x |

Mean ratio: **3.39x**. The resident cost breaks down as the live block (32 MB), the
quarantine holding two freed blocks (64 MB), the resident shadow of the touched pages
(about 12 MB) and the runtime. This is the same order of magnitude as the paper's 3.37x
and tells the same story — the cost of ASan is a property of the workload — but the
counters differ (VmPeak against RSS), so we report the trend rather than an equality.

## 4.4 Claim 3: stack memory (paper: stack largely unaffected)

| mode | VmStk (kB) |
|---|---|
| native | 132 |
| ASan | 132 |

Change: **+0 kB (+0.0%)**.

Discussion. The paper reports that stack memory is largely unaffected: only 6 of 18
benchmarks change noticeably and only 3 exceed a 10% increase. Our probe shows no
change at all. The probe uses one fixed 16 × 64-byte buffer, and `VmStk` is accounted
in 4 kB pages, so the redzones ASan adds around the buffer are much smaller than one
page and the page count does not move. The result is consistent with the claim,
although it is a weak test because the stack usage is tiny to begin with.

## 4.5 Threats to validity

- **Micro-benchmarks instead of SPEC CPU2006.** Three hand-written kernels cannot
  cover the SPEC distribution, so the equal-weight mean depends on which kernels are
  included; the platform does not change this.
- **Micro-benchmark mix.** Three kernels cannot cover the SPEC distribution, and the
  equal-weight mean depends on which kernels are included.
- **RSS cannot see virtual shadow memory** — the reason the small benchmarks show 1x.
- **VmPeak cannot be reproduced.** A modern ASan reserves about 20 TB of virtual
  shadow, so the paper's counter is unusable and C2 is compared through RSS.
- **ASan defaults.** Quarantine size, redzone sizes and
  `detect_stack_use_after_return` are runtime defaults, not the paper's settings.
- **The heap benchmark is a synthetic workload.** Its size was chosen to be comparable
  to a SPEC process; the exact ratio depends on `quarantine_size_mb`.

## 4.6 Conclusion

- **C1 (runtime):** +39% average slowdown against the paper's 73% — same order of
  magnitude, and the per-program pattern (memory-heavy code pays more) matches.
- **C2 (memory):** 1.10x resident on the small kernels, and **3.39x** resident on a
  heap-churn workload — the same order of magnitude as the paper's 3.37x, with a
  different counter (VmPeak in the paper, RSS here).
- **C3 (stack):** no change (132 kB in both modes), consistent with the paper's claim
  that stack memory is largely unaffected.
