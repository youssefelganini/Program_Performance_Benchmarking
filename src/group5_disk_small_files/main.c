#define _POSIX_C_SOURCE 200809L
#define _DARWIN_C_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

enum
{
    TRIALS = 5
};
#define MIN_TRIAL_SECONDS 3.0
static double now_seconds(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}
static int make_dir(char *path, size_t cap)
{
    snprintf(path, cap, "./small_file_benchmark_XXXXXX");
    return mkdtemp(path) != NULL;
}

int main(void)
{
    const int counts[] = {100, 1000, 10000};
    char dir[128], path[256];
    puts("program,file_count,trial,create_seconds,create_repetitions,delete_seconds,delete_repetitions");
    for (size_t s = 0; s < sizeof counts / sizeof counts[0]; ++s)
    {
        int n = counts[s];
        for (int trial = 1; trial <= TRIALS; ++trial)
        {
            double create_elapsed = 0.0;
            unsigned create_repetitions = 0;
            do
            {
                if (!make_dir(dir, sizeof dir))
                {
                    perror("mkdtemp");
                    return 1;
                }
                double start = now_seconds();
                for (int i = 0; i < n; ++i)
                {
                    snprintf(path, sizeof path, "%s/file_%05d.txt", dir, i);
                    FILE *f = fopen(path, "w");
                    if (!f)
                    {
                        perror("fopen");
                        return 1;
                    }
                    if (fputs("benchmark file\n", f) == EOF || fclose(f) != 0)
                    {
                        perror("write/close");
                        return 1;
                    }
                }
                create_elapsed += now_seconds() - start;
                ++create_repetitions;
                for (int i = 0; i < n; ++i)
                {
                    snprintf(path, sizeof path, "%s/file_%05d.txt", dir, i);
                    if (unlink(path) != 0)
                    {
                        perror("unlink");
                        return 1;
                    }
                }
                if (rmdir(dir) != 0)
                {
                    perror("rmdir");
                    return 1;
                }
            } while (create_elapsed < MIN_TRIAL_SECONDS);
            double create_seconds = create_elapsed / create_repetitions;

            unsigned delete_repetitions = 0;
            double delete_elapsed = 0.0;
            do
            {
                if (!make_dir(dir, sizeof dir))
                {
                    perror("mkdtemp");
                    return 1;
                }
                for (int i = 0; i < n; ++i)
                {
                    snprintf(path, sizeof path, "%s/file_%05d.txt", dir, i);
                    FILE *f = fopen(path, "w");
                    if (!f)
                    {
                        perror("fopen");
                        return 1;
                    }
                    if (fputs("benchmark file\n", f) == EOF || fclose(f) != 0)
                    {
                        perror("write/close");
                        return 1;
                    }
                }
                double delete_start = now_seconds();
                for (int i = 0; i < n; ++i)
                {
                    snprintf(path, sizeof path, "%s/file_%05d.txt", dir, i);
                    if (unlink(path) != 0)
                    {
                        perror("unlink");
                        return 1;
                    }
                }
                delete_elapsed += now_seconds() - delete_start;
                ++delete_repetitions;
                if (rmdir(dir) != 0)
                {
                    perror("rmdir");
                    return 1;
                }
            } while (delete_elapsed < MIN_TRIAL_SECONDS);
            double delete_seconds = delete_elapsed / delete_repetitions;
            printf("small_file_create_delete,%d,%d,%.9f,%u,%.9f,%u\n", n, trial, create_seconds, create_repetitions, delete_seconds, delete_repetitions);
        }
    }
    return 0;
}
