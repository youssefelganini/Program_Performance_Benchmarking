#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { LIMIT = 10000000, TRIALS = 5 };
typedef struct { int start, end; uint64_t count; } Worker;

static double now_seconds(void) {
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}
static int is_prime(int n) {
    if (n < 2) return 0;
    if ((n & 1) == 0) return n == 2;
    for (int d = 3; d <= n / d; d += 2) if (n % d == 0) return 0;
    return 1;
}
static void *count_range(void *arg) {
    Worker *w = arg;
    for (int n = w->start; n <= w->end; ++n) w->count += (uint64_t)is_prime(n);
    return NULL;
}

int main(void) {
    const int thread_counts[] = {1, 2, 4, 8};
    puts("program,limit,threads,trial,seconds,prime_count");
    for (size_t x = 0; x < sizeof thread_counts / sizeof thread_counts[0]; ++x) {
        int count = thread_counts[x];
        for (int trial = 1; trial <= TRIALS; ++trial) {
            pthread_t threads[8]; Worker workers[8];
            double start = now_seconds();
            for (int i = 0; i < count; ++i) {
                workers[i] = (Worker){ .start = 2 + (int)(((int64_t)(LIMIT - 1) * i) / count),
                    .end = 1 + (int)(((int64_t)(LIMIT - 1) * (i + 1)) / count), .count = 0 };
                if (workers[i].start < 2) workers[i].start = 2;
                if (pthread_create(&threads[i], NULL, count_range, &workers[i]) != 0) {
                    perror("pthread_create"); return 1;
                }
            }
            uint64_t total = 0;
            for (int i = 0; i < count; ++i) {
                pthread_join(threads[i], NULL); total += workers[i].count;
            }
            double elapsed = now_seconds() - start;
            printf("parallel_prime_count,%d,%d,%d,%.9f,%llu\n", LIMIT, count, trial, elapsed,
                   (unsigned long long)total);
        }
    }
    return 0;
}
