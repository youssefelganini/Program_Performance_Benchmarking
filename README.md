# Program Performance Benchmarking

C project for the five programs selected from the lab assignment. Each program has its own source folder and can be built and measured separately.

## Selected programs

| Group | Selection | Program |
| --- | --- | --- |
| Group 1: CPU (single core) | C | Matrix multiplication with loops (100x100, 200x200, 400x400) |
| Group 2: Multi-core / parallel | B | Count primes up to 10^7 using 1, 2, 4, and 8 POSIX threads |
| Group 3: Graphics | A | Bouncing balls animation (100, 1,000, 10,000 balls), measured in FPS |
| Group 4: Memory | C | Sum a 2D array by rows vs. columns (1000x1000, 3000x3000, 5000x5000) |
| Group 5: Disk / files | B | Create and delete 100, 1,000, and 10,000 small files |

## Team

1. Youssef Mohamed Mahmoud Abdelhamid
2. Youssef Diaa Abdelmohsen Mahmoud Elghanam
3. Mohamed Mahmoud
4. Abdullah Elsherbiny
5. Adham Hamada

## Project layout

```text
.
├── docs/                         Assignment notes and setup documentation
├── src/
│   ├── group1_cpu_matrix/        Group 1, question C
│   ├── group2_parallel_primes/   Group 2, question B
│   ├── group3_graphics_bouncing_balls/  Group 3, question A
│   ├── group4_memory_row_vs_column/      Group 4, question C
│   └── group5_disk_small_files/  Group 5, question B
├── results/
│   ├── raw/                      Individual trial measurements
│   └── summary/                  Averages, standard deviations, charts data
└── report/
    ├── device-specifications.md  Device details and platform instructions
    └── report-template.md        Report outline
```

Keep the team report and its supporting material in `report/`.

## Measurement notes

- Each of the five members should run all five programs on their own device.
- Use the assignment's fixed input sizes and five trials built into each program; do not change them between members. Matrix and memory programs repeat each measured workload within a trial until at least three seconds of timed work has elapsed, then report average time per multiply/pass. The file program repeats each create/delete setting until that phase has accumulated at least three seconds of timed work. New raw CSVs include repetition counts.
- Save unedited trial data in `results/raw/`; put calculated means and standard deviations in `results/summary/`.
- Record each device's CPU, core count, RAM, GPU, storage type, and operating system in the report.
- Group 3 needs SDL2 and an accelerated renderer. Record the SDL2 version in the report.

## Build and run

The five programs are implemented in C. Run `make console` for the four terminal programs; SDL2 development files and `pkg-config` are required for Group 3 (`make graphics`). Run `make all` to build everything once SDL2 is installed. The Makefile detects a missing SDL2 package and prints an install command for Ubuntu, macOS, or MSYS2 Windows. The `make run-*` targets request normal closure of visible app windows on Ubuntu/X11, macOS, and Windows/MSYS2, leaving terminal windows open. Each executable prints CSV results. Fixed inputs, repeated-work timing, setup, and example commands are documented in [docs/benchmark-protocol.md](docs/benchmark-protocol.md). Existing raw and summary files are preserved; measurements collected before the repeated-work timing change should not be combined with new-protocol results in final comparisons.

### Graphics GPU identification

GPU selection happens when the graphics program runs, not when it compiles. It automatically writes `installed_gpus`, `active_gpu`, and `sdl_renderer_backend` columns into each graphics result row. On Linux, `active_gpu` is inferred from the graphics driver loaded by the running process, but may be `unknown`; use the verification steps below if it cannot identify the adapter. On macOS and Windows, the installed GPU list is automatic; when multiple GPUs are installed, SDL2 may not expose which physical adapter the OS selected, so `active_gpu` will say `OS-selected; SDL2 cannot identify the active adapter`. The `make run-graphics` target copies the detected GPU values into the matching member's row in `report/device-specifications.md`; replace an unknown value with the verified GPU. Use `MEMBER="Full Name"` when running for a teammate other than the default member. The SDL backend is recorded separately from the physical GPU model.

If the active adapter is reported as unknown or OS-selected, verify it while the benchmark is running: on Ubuntu, install `mesa-utils` so `glxinfo -B` can report the OpenGL renderer; `nvidia-smi` can also show NVIDIA activity when the NVIDIA driver is working. On Windows, use Task Manager's GPU Engine column for `graphics_benchmark.exe` and map the GPU number in the Performance tab. On macOS, System Information lists the installed GPUs, while macOS chooses the active adapter automatically on dual-GPU systems.

