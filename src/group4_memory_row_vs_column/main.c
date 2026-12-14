#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { TRIALS = 5 };
#define MIN_TRIAL_SECONDS 3.0
static volatile uint64_t result_sink;
static double now_seconds(void) {
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

int main(void) {
    const int sizes[] = {1000, 3000, 5000};
    puts("program,order,size,trial,seconds_per_pass,repetitions,checksum");
    for (size_t s = 0; s < sizeof sizes / sizeof sizes[0]; ++s) {
        int n = sizes[s];
        uint32_t *a = malloc((size_t)n * n * sizeof *a);
        if (!a) { perror("malloc (array needs up to 100 MB)"); return 1; }
        for (size_t i = 0, total = (size_t)n * n; i < total; ++i) a[i] = (uint32_t)((i * 13u + 5u) % 100u);
        for (int trial = 1; trial <= TRIALS; ++trial) {
            double start = now_seconds();
            uint64_t sum = 0;
            unsigned repetitions = 0;
            double elapsed;
            do {
                sum = 0;
                for (int row = 0; row < n; ++row)
                    for (int col = 0; col < n; ++col) sum += a[(size_t)row * n + col];
                ++repetitions;
                elapsed = now_seconds() - start;
            } while (elapsed < MIN_TRIAL_SECONDS);
            result_sink += sum;
            printf("array_sum,row,%d,%d,%.9f,%u,%llu\n", n, trial, elapsed / repetitions, repetitions, (unsigned long long)sum);

            start = now_seconds();
            repetitions = 0;
            do {
                sum = 0;
                for (int col = 0; col < n; ++col)
                    for (int row = 0; row < n; ++row) sum += a[(size_t)row * n + col];
                ++repetitions;
                elapsed = now_seconds() - start;
            } while (elapsed < MIN_TRIAL_SECONDS);
            result_sink += sum;
            printf("array_sum,column,%d,%d,%.9f,%u,%llu\n", n, trial, elapsed / repetitions, repetitions, (unsigned long long)sum);
        }
        free(a);
    }
    return result_sink == UINT64_MAX;
}
