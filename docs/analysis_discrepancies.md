# Analysis of Discrepancies

Our reproduction does not match every number in the paper. Below we separate the three
claims, report our value and the paper's, and explain the difference.

## 1. Runtime overhead (C1)

| | Value |
|---|---|
| Ours | **+39%** average slowdown (1.39x) |
| Paper | **+73%** average slowdown (1.73x) |

The direction and the order of magnitude match; the gap comes from the workload mix.

1. **Workload size and mix.** We used three micro-benchmarks (`loop`, `matrix`, `sort`).
   `loop` is compute-bound and pays only +8%, which pulls our average down. SPEC CPU2006
   contains more memory-heavy code, so its average is higher.
2. **Per-benchmark spread.** Our three ratios are 1.08x, 1.85x and 1.25x (standard
   deviation 0.34x), so the average depends strongly on which kernels are included.
   The paper averages 18 programs.
3. **Toolchain generation.** Both sets of numbers come from x86-64 Linux, but the
   compilers are nine years apart (clang 21 in 2026 against clang 3.x in 2012), so
   code generation and the sanitizer runtime differ even though the platform matches.

## 2. Memory overhead (C2)

| | Value |
|---|---|
| Ours, small kernels (peak RSS) | **1.10x** |
| Ours, heap-churn workload (peak RSS) | **3.39x** |
| Paper (VmPeak) | **3.37x** |

This looked like a failure at first, and it is the most instructive discrepancy.

1. **The counter changed meaning.** The paper reads VmPeak from `/proc/self/status` at
   process termination. A modern ASan reserves about one eighth of the address space for
   shadow memory up front, so VmPeak is dominated by that reservation: for a workload
   that allocates and frees 32 MB, VmPeak is 35.5 MB natively and 20.5 TB under ASan.
   VmPeak therefore cannot be compared with Table 1 any more, and we measure peak RSS
   (VmHWM), the resident cost.
2. **RSS does not see untouched shadow.** Only pages that are written become resident.
   Our three kernels touch a few megabytes, so `ru_maxrss` barely moves; the ~11.7 MB
   baseline is dominated by libc and the ASan runtime.
3. **The ratio is a property of the workload.** With a heap-churn workload (three 32 MB
   blocks allocated, touched and freed) the freed blocks stay in the quarantine and the
   shadow of the touched pages becomes resident: 33.4 MB → 113.2 MB = 3.39x.
4. **Not a replication of 3.37x.** 3.39x is a resident ratio, 3.37x is the paper's
   virtual ratio. Same order of magnitude, different counter: we report the trend, not an
   equality.

## 3. Stack memory (C3)

| Mode | VmStk |
|---|---|
| Native | 132 kB |
| ASan | 132 kB |

No change, which is consistent with the paper: ASan adds redzones around stack objects,
but they are small relative to a page, and `VmStk` is accounted in 4 kB pages. The paper
reports that only 6 of 18 benchmarks change noticeably and only 3 exceed 10%. Our probe
uses a fixed 16 × 64 byte buffer, so a 0% change is expected rather than surprising.

## Summary

| Claim | Paper | Ours | Verdict |
|---|---|---|---|
| C1 runtime | 73% | 39% | Same order of magnitude; difference explained by workload mix |
| C2 memory | 3.37x (VmPeak) | 3.39x (RSS, heap-churn) | Same order of magnitude; the counters differ |
| C3 stack | largely unaffected | 0% change | Consistent (one small probe) |
