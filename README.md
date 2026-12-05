# CS340-ASAN-Reproduction
> Course: CS340 Operating Systems, Academic Year 2026-2027
> Paper: AddressSanitizer: A Fast Address Sanity Checker
> Paper link: https://www.usenix.org/system/files/conference/atc12/atc12-final39.pdf
> Official documentation: https://clang.llvm.org/docs/AddressSanitizer.html

## Group Members
| Student ID | Full Name | GitHub Username |
|------------|-----------|----------------|
| 1240016877 | 黄旻烨 | @mibugi127 |
| 1240021797 | 刘莆 | @liupu006 |
| 1240017218 | 黄锦晨 | @LeoH321 |
| 1240036451 | 谭蕊| @TANRUI94 |

## Project Overview
This project tests core performance and bug-detection claims from the
AddressSanitizer ATC 2012 paper.

## Claims Under Test (Based on Plan B)
*According to the requirements, each claim is strictly linked to a table or figure in the paper.*

- **Claim 1 (C1 - Runtime Performance):** ASAN incurs an average runtime slowdown of 73%
  compared to uninstrumented code. *(Ref: Paper Figure 2)*
- **Claim 2 (C2 - Memory Overhead):** ASAN incurs an average memory increase of 3.37x.
  *(Ref: Paper Table 1)*
- **Claim 3 (C3 - Stack Performance):** Stack memory usage is largely unaffected by ASAN;
  out of 18 benchmarks only 6 show obvious changes and only 3 exceed a 10% increase.
  *(Ref: Paper Table 2)*

## Repository Information
- Starting code / reference: LLVM/Clang AddressSanitizer implementation (stock `-fsanitize=address`)
- Recorded original commit: N/A (using stock compiler instrumentation)
- List of modified files: `Makefile`, `scripts/` (all `.sh`, `.py` scripts), `experiments/bugs/`, `experiments/perf/`

## Artifacts and Screenshots
- **Presentation slides:** `doc/presentation/AddressSanitizer_Presentation.pdf` (and `.pptx` source).
- **Final report:** `docs/report.pdf` (6 pages) and its editable source `docs/report.docx`.
- **Bug detection screenshots:** four ASan reports in `docs/images/`
  (double-free, heap overflow, stack overflow, use-after-free).
- **Comparison chart:** `docs/figures/overhead_bar.png` (paper vs ours, C1 and C2).
- **Results tables:** `docs/results_tables.md`.
- **Full results section:** `docs/results.md`.
- **Analysis of discrepancies:** `docs/analysis_discrepancies.md`.

## Environment Requirements

### Tested environments
| Purpose | System | Compiler |
|---|---|---|
| All experiments (bug reports and measurements) | WSL2, Ubuntu 26.04, x86-64 | Ubuntu clang 21.1.8 |

### Dependencies
- `python3` (for the measurement and plotting scripts)
- `pandas`, `matplotlib`, `numpy` (for data processing and plotting)
- `matplotlib` (plot script only)
- Git

## Build & Run Instructions

### 1. Clone the repository
```bash
git clone git@github.com:mibugi127/CS340-ASAN-Reproduction.git
cd CS340-ASAN-Reproduction
```

### 2. Build the ASan binaries
```bash
make
```
This produces `build/bugs/*` and `build/perf/*` (compiled with
`-O2 -fsanitize=address -fno-omit-frame-pointer -g`).

### 3. Build the native baseline
```bash
make base
```
This produces `build/perf_base/*_base` (same sources with `-O2 -g`, no sanitizer).

### 4. Run a bug demo
```bash
./build/bugs/overflow
```
Expected output: an `ERROR: AddressSanitizer: heap-buffer-overflow` report, exit code 1.

### 5. Collect the performance data
```bash
bash scripts/run_all.sh
```
The script runs the bug demos, then measures `loop`, `matrix`, `sort` and `heap`
(one warm-up run discarded, then `RUNS` measured runs each; the recorded data used seven), and writes:

```
results/timing.csv
results/heap.csv
results/stack.csv
results/summary.md
```

The number of measured runs is controlled by `RUNS` (default 3):
```bash
RUNS=7 bash scripts/run_all.sh
```

### 5b. Repeat a run without overwriting the recorded data
Tag the run with `PLATFORM` so the CSV files get a prefix:

```bash
make clean && make && make base
PLATFORM=rerun python3 scripts/run_bench.py
```

This writes `results/rerun_timing.csv`, `results/rerun_heap.csv` and
`results/rerun_stack.csv`. The stack probe reads `/proc/self/status`, so the
stack file is only produced on Linux.


### 6. Regenerate the comparison chart
```bash
python3 scripts/plot_overhead.py
```
Writes `docs/figures/overhead_bar.png`.

### 7. Reproduce the VmPeak observation
The paper measured memory overhead through VmPeak. A modern ASan makes that counter
unusable, which the probe shows directly:

```bash
make && make base
./build/perf_base/vmpeak_probe_base    # VmPeak around 35 MB
./build/perf/vmpeak_probe              # VmPeak around 20 TB
```

The probe allocates, touches and frees 32 MB and then prints `VmPeak` and `VmHWM` from
`/proc/self/status`. See `docs/analysis_discrepancies.md` for what this means for C2.

### 8. Docker (optional)
```bash
docker build -t asan-repro .
docker run -it --rm asan-repro
```

## Results at a Glance
| Claim | Paper | Ours | Status |
|---|---|---|---|
| C1 runtime | 73% | +39% | Same order; not numerically reproduced |
| C2 memory | 3.37x (VmPeak) | 3.39x (RSS, heap-churn) | Same order; different counter |
| C3 stack | largely unaffected | 0% change | Consistent (one small probe) |

See `docs/analysis_discrepancies.md` for why C1 is lower than the paper's value.

## Extension: the memory ratio depends on the quarantine size

We changed one factor only, `ASAN_OPTIONS=quarantine_size_mb`, on the heap workload
(three 32 MB blocks, allocated, touched and freed). Native peak RSS is 33.4 MB.

| quarantine_size_mb | ASan peak RSS (MB) | Ratio |
|---|---|---|
| 64 | 76.9 | 2.30x |
| 256 (default) | 113.1 | 3.39x |
| 1024 | 113.1 | 3.38x |

The quarantine keeps at most a fixed amount of freed memory: at 64 MB only one freed
block is retained, at 256 MB two are retained, and beyond that nothing changes because
there are no more freed blocks to keep. So the paper's 3.37x is not a constant; it holds
when the quarantine is large relative to the program's allocation.

Raw data: `results/extension_quarantine.csv`. Full discussion: Section 6 of `docs/report.pdf`.
