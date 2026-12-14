# Program Performance Benchmarking Report

## Team members and devices

Fill in the shared table in [`device-specifications.md`](device-specifications.md), then include that completed table here in the final report.

## Programs

For each program, describe what it does, the tested input sizes, the hardware component it mainly measures, the language, the source used (team-written code or a cited external source), the compiler and version, and any libraries used. State that Group 2 uses POSIX threads (not processes), identify the SDL2 renderer used for Group 3, and explain the repeated-work timing for small matrix, memory, and file settings.

1. Group 1C: matrix multiplication with loops (100x100, 200x200, 400x400)
2. Group 2B: prime counting up to 10^7 with 1, 2, 4, and 8 POSIX threads
3. Group 3A: bouncing balls animation (100, 1,000, 10,000 balls), measured in FPS
4. Group 4C: sum a 2D array by rows and by columns (1000x1000, 3000x3000, 5000x5000)
5. Group 5B: create and delete 100, 1,000, and 10,000 small files

## Method

Describe how inputs were kept consistent, how many trials were run, and the conditions used for each device. Use five trials per setting, keep laptops plugged in, and close other applications. Explain that new matrix and memory CSVs report average seconds per multiply/pass and file CSVs report average seconds per create/delete setting, after repeated timed work within each trial. Keep measurements collected under the earlier CSV format separate from new-protocol results.

## Results

Add result tables with each trial, mean, and standard deviation. Store raw measurements under `../results/raw/` and summary data under `../results/summary/`.

## Charts

Add charts comparing input size and device performance for each program.

## Analysis

Discuss the fastest device for each program, the main hardware bottleneck, how performance changed with input size, parallel speedup and its limits, and surprising results.

## Conclusion and contributions

Summarize the findings and list each member's contribution.
