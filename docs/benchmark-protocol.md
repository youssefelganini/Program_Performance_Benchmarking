# Standard benchmark inputs and run protocol

The input sizes and trial counts are compiled into the programs. Do not pass custom input arguments or edit the input-size constants when collecting team results. Matrix and memory programs repeat each exact workload within a trial until at least three seconds of timed work has elapsed; their CSV reports average seconds per multiply/pass and the repetition count. The file program repeats each exact create or delete setting until that phase accumulates at least three seconds of timed work, and reports average seconds per setting and the repetition count. This preserves the assignment's input sizes while ensuring small settings perform enough timed work. Each program prints CSV rows to standard output; save each member's output as a separate file under `results/raw/`.

| Program | Fixed workload | Repeats |
| --- | --- | --- |
| Group 1C, matrix multiplication | Square matrices 100x100, 200x200, 400x400 | 5 per size |
| Group 2B, prime counting | Count primes from 2 through 10,000,000 with 1, 2, 4, and 8 POSIX threads | 5 per thread count |
| Group 3A, bouncing balls | 100, 1,000, and 10,000 balls in a 1280x720 window; 5 seconds per run | 5 per ball count |
| Group 4C, memory traversal | 1000x1000, 3000x3000, 5000x5000 arrays; row order and column order | 5 per size and order |
| Group 5B, small files | Create then delete 100, 1,000, and 10,000 files, each containing the same short line | 5 per file count |

## Record each device's specifications

For every member, record CPU/model, physical and logical core counts, RAM, GPU, storage type and size, and operating-system version in [`report/device-specifications.md`](../report/device-specifications.md). Replace the `[fill in]` cells in its table and save the Markdown file (`.md`) in a text editor. The `make run-graphics` command copies detected Installed GPU(s) and GPU-used values into that member's row. If the active GPU is reported as `unknown`, verify it using the platform instructions below and replace the unknown value. That file is the team's shared device-specifications record.

- **macOS:** Apple menu > **System Settings > General > About > System Report**. Review Hardware, Graphics/Displays, Storage, and Software. Or run `system_profiler SPHardwareDataType SPDisplaysDataType SPStorageDataType SPSoftwareDataType` in Terminal.
- **Ubuntu:** run `lscpu`, `free -h`, `lspci | grep -Ei 'VGA|3D|Display'`, `lsblk -d -o NAME,ROTA,SIZE,MODEL`, and `cat /etc/os-release` in Terminal.
- **Windows 10/11:** Settings > **System > About** has processor, RAM, device, and Windows details. Task Manager > **Performance** shows CPU cores, GPU, and drive types. For more detail, run `msinfo32` or use the PowerShell commands in the device-specifications file.

## Build

Install a C11 compiler, `make`, Python 3, and POSIX threads. SDL2 development files plus `pkg-config` are needed for Group 3. Python 3 is used to update the device-specifications GPU cells automatically after the graphics run and to summarize results. The Makefile checks for SDL2 and prints the matching install command if it is missing:

- Ubuntu: `sudo apt update && sudo apt install build-essential libsdl2-dev pkg-config`
- macOS with Homebrew: `brew install sdl2 pkg-config`
- Windows: use the MSYS2 UCRT64 terminal and install the UCRT64 GCC, Make, SDL2, and pkgconf packages with `pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-pkgconf`.

Run `make console` to build the four non-graphics programs. Run `make graphics` to build the SDL2 program, or `make all` after installing SDL2. Binaries are written to `bin/`. On Windows, run Make from the MSYS2 UCRT64 terminal so its POSIX threading and shell tools are available. The `make run-*` window-closing helper currently requires `wmctrl` on an X11-compatible Linux desktop; on macOS and Windows, close other apps manually and launch the binaries from the terminal.

## Run and save raw output

Run commands from the project root so that Group 5 uses the same local filesystem as the project. Each `make run-*` target requests a normal close for visible non-terminal app windows, waits three seconds, then starts the benchmark. On Ubuntu/X11, install `wmctrl` with `sudo apt install wmctrl`; on macOS it uses AppleScript, and on Windows/MSYS2 it uses PowerShell. macOS may ask for permission to control apps. Resolve any save prompts before measurement starts. Terminal windows remain open. Each setting has five trials, with repeated timed work as described above. Example output naming:

```sh
make run-matrix > "results/raw/Youssef Mohamed Mahmoud Abdelhamid_matrix.csv"
make run-primes > "results/raw/Youssef Mohamed Mahmoud Abdelhamid_primes.csv"
make run-memory > "results/raw/Youssef Mohamed Mahmoud Abdelhamid_memory.csv"
make run-files > "results/raw/Youssef Mohamed Mahmoud Abdelhamid_files.csv"
make run-graphics > "results/raw/Youssef Mohamed Mahmoud Abdelhamid_graphics.csv"
```

These examples use Youssef Mohamed Mahmoud Abdelhamid's name. For another teammate, replace the name in each quoted filename with the full name from the README and device-specifications table. Do not run several benchmarks at once. Plug in the laptop, select the same power mode where possible, and record device specifications and operating system. Run graphics with its window visible and do not interact until it finishes. The graphics CSV records the installed GPUs, detected active GPU where supported, and SDL renderer backend on each trial row. Save stdout as raw output; do not edit the CSV. To close windows manually, run the binary directly instead of using a `make run-*` target. Existing CSVs are retained as historical measurements from the earlier timing protocol; rerun each member's full five-program set before comparing results that include the new protocol.

## Calculate averages and standard deviations

After all five raw CSV files for a member are present, run:

```sh
make summarize MEMBER="Youssef Mohamed Mahmoud Abdelhamid"
```

The summarizer checks for five trials in every setting and writes means plus sample standard deviations to `results/summary/Youssef Mohamed Mahmoud Abdelhamid_summary.csv`. Replace the quoted name with the teammate's full name and ensure their five raw CSV filenames use that same name. It summarizes graphics FPS and reports create and delete times separately for the small-file benchmark.

## Interpretation notes

- These programs report elapsed seconds and workload/checksum information in CSV. The graphics program reports frames and FPS.
- Group 2 includes thread creation and joining in each timed run. This is part of the measured parallel program.
- Group 4 uses one 32-bit integer array (up to 100 MB), initialized before timing. The same array values are read in both traversal orders.
- Group 5 creates files in a fresh temporary directory under the project directory and removes them after each trial. Run the project from the same storage device on every member's machine; filesystem and mount options can affect results.
- Group 3 requires an accelerated SDL2 renderer. If the program reports that none is available, record that fact; do not substitute a different renderer because that changes the workload.
- The graphics binary automatically records installed GPU models, its SDL renderer backend, and the active GPU where the operating system exposes it to the process. On macOS or Windows systems with multiple GPUs, `active_gpu` may say `OS-selected; SDL2 cannot identify the active adapter`; use the platform-specific verification steps in the README if the exact adapter is required. By default, `make run-graphics` updates Youssef Mohamed Mahmoud Abdelhamid's row; set `MEMBER="Full Name"` to update a different teammate's row.
- Device results are comparable only when each member uses the same source revision, compiler optimization flags, workload constants, and run procedure. Record compiler and SDL2 versions in the report.
