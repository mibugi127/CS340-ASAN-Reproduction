# Environment Survey

All experiments in this repository — the four bug demonstrations and the three
performance claims — were produced on one machine, so the numbers and the
screenshots describe the same setup.

## 1. Hardware
*   **CPU:** x86-64 laptop (Windows 11 host, WSL2 virtual machine, 32 vCPUs visible)
*   **RAM:** 7 GB visible inside the WSL2 VM

## 2. Software
*   **Environment:** WSL2 on Windows 11
*   **Distribution:** Ubuntu 26.04 LTS
*   **Kernel:** 6.18.58.1-microsoft-standard-WSL2
*   **Compiler:** Ubuntu clang 21.1.8
*   **Build tools:** GNU Make, Python 3.14, matplotlib

## 3. Deviations from the Paper's Setup
*   **Original paper environment:** x86-64 Linux with the clang 3.x toolchain of 2012.
*   **Our setup:** x86-64 Linux (WSL2) with clang 21.1.8.
*   **Consequence:** the architecture and the operating system family match the
    paper, but the ASan implementation is nine years newer. Absolute overhead
    therefore differs; the project tests whether the three claims hold in
    direction and order of magnitude rather than reproducing the exact numbers.
*   **Tooling:** leak detection is disabled (`ASAN_OPTIONS=detect_leaks=0`) so that
    the timing runs measure the instrumentation cost and not the leak check at exit.
