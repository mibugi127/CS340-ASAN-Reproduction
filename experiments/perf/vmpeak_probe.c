/*
 * vmpeak_probe.c - why the paper's memory counter is not usable today.
 *
 * The ATC 2012 paper measured memory overhead by reading the VmPeak field of
 * /proc/self/status at process termination.  A modern AddressSanitizer reserves
 * about one eighth of the address space for shadow memory up front, so VmPeak is
 * dominated by that reservation regardless of how much memory the program uses.
 *
 * Build and run both variants:
 *     make && make base
 *     ./build/perf_base/vmpeak_probe      # VmPeak of a normal process
 *     ./build/perf/vmpeak_probe           # VmPeak with ASan enabled
 *
 * Expected: a few tens of megabytes without ASan, about 20 TB with ASan.
 * The resident peak (VmHWM) stays in the tens of megabytes in both cases.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHUNK (32u << 20)
#define PAGE  4096

static void report(void) {
    FILE *f = fopen("/proc/self/status", "r");
    char line[256];
    if (!f) {
        printf("VmPeak: not available on this platform\n");
        return;
    }
    while (fgets(line, sizeof line, f)) {
        if (!strncmp(line, "VmPeak:", 7) || !strncmp(line, "VmHWM:", 6))
            fputs(line, stdout);
    }
    fclose(f);
}

int main(void) {
    volatile unsigned char *p = malloc(CHUNK);
    if (!p) {
        fprintf(stderr, "allocation failed\n");
        return 1;
    }
    for (size_t i = 0; i < CHUNK; i += PAGE)
        p[i] = (unsigned char)(i & 0xff);

    printf("touch result: %d\n", (int)p[0]);
    free((void *)p);

    report();
    return 0;
}
