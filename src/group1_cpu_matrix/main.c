#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { TRIALS = 5 };
#define MIN_TRIAL_SECONDS 3.0
static volatile uint64_t result_sink;

static double now_seconds(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

int main(void) {
    const int sizes[] = {100, 200, 400};
    puts("program,size,trial,seconds_per_multiply,repetitions,checksum");
    for (size_t s = 0; s < sizeof sizes / sizeof sizes[0]; ++s) {
        int n = sizes[s];
        double *a = malloc((size_t)n * n * sizeof *a);
        double *b = malloc((size_t)n * n * sizeof *b);
        double *c = malloc((size_t)n * n * sizeof *c);
        if (!a || !b || !c) { perror("malloc"); free(a); free(b); free(c); return 1; }
        for (int i = 0; i < n * n; ++i) {
            a[i] = (double)((i * 17 + 3) % 101) / 101.0;
            b[i] = (double)((i * 29 + 7) % 97) / 97.0;
        }
        for (int trial = 1; trial <= TRIALS; ++trial) {
            double start = now_seconds();
            unsigned repetitions = 0;
            double elapsed;
            do {
                for (int i = 0; i < n * n; ++i) c[i] = 0.0;
                for (int i = 0; i < n; ++i)
                    for (int k = 0; k < n; ++k) {
                        double aik = a[(size_t)i * n + k];
                        for (int j = 0; j < n; ++j)
                            c[(size_t)i * n + j] += aik * b[(size_t)k * n + j];
                    }
                ++repetitions;
                elapsed = now_seconds() - start;
            } while (elapsed < MIN_TRIAL_SECONDS);
            double per_run = elapsed / repetitions;
            uint64_t checksum = 0;
            for (int i = 0; i < n * n; i += n + 1) checksum += (uint64_t)(c[i] * 1000000.0);
            result_sink += checksum;
            printf("matrix_multiply,%d,%d,%.9f,%u,%llu\n", n, trial, per_run, repetitions, (unsigned long long)checksum);
        }
        free(a); free(b); free(c);
    }
    return result_sink == UINT64_MAX;
}
