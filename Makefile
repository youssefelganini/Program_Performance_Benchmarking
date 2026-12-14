CC ?= cc
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic
BIN := bin
MEMBER ?= Youssef Mohamed Mahmoud Abdelhamid
UNAME_S := $(shell uname -s 2>/dev/null)

ifeq ($(UNAME_S),Darwin)
SDL2_INSTALL_HINT := brew install sdl2 pkg-config
else ifneq (,$(findstring MINGW,$(UNAME_S)))
SDL2_INSTALL_HINT := pacman -S mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-pkgconf
else ifneq (,$(findstring MSYS,$(UNAME_S)))
SDL2_INSTALL_HINT := pacman -S mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-pkgconf
else
SDL2_INSTALL_HINT := sudo apt update && sudo apt install libsdl2-dev pkg-config
endif

.PHONY: all console graphics sdl2-check clean close-apps summarize run-matrix run-primes run-memory run-files run-graphics
all: console graphics
console: $(BIN)/matrix_benchmark $(BIN)/prime_benchmark $(BIN)/memory_benchmark $(BIN)/file_benchmark

$(BIN):
	@mkdir -p $(BIN)

$(BIN)/matrix_benchmark: src/group1_cpu_matrix/main.c | $(BIN)
	@$(CC) $(CFLAGS) $< -o $@

$(BIN)/prime_benchmark: src/group2_parallel_primes/main.c | $(BIN)
	@$(CC) $(CFLAGS) $< -pthread -o $@

$(BIN)/memory_benchmark: src/group4_memory_row_vs_column/main.c | $(BIN)
	@$(CC) $(CFLAGS) $< -o $@

$(BIN)/file_benchmark: src/group5_disk_small_files/main.c | $(BIN)
	@$(CC) $(CFLAGS) $< -o $@

graphics: sdl2-check $(BIN)/graphics_benchmark
sdl2-check:
	@command -v pkg-config >/dev/null 2>&1 || { echo "pkg-config is missing. Install SDL2 development files with: $(SDL2_INSTALL_HINT)" >&2; exit 1; }
	@pkg-config --exists sdl2 || { echo "SDL2 was not found by pkg-config. Install it with: $(SDL2_INSTALL_HINT)" >&2; exit 1; }

$(BIN)/graphics_benchmark: src/group3_graphics_bouncing_balls/main.c sdl2-check | $(BIN)
	@$(CC) $(CFLAGS) $< $$(pkg-config --cflags --libs sdl2) -o $@

run-matrix: $(BIN)/matrix_benchmark
	@./scripts/close_apps.sh
	@./$(BIN)/matrix_benchmark
run-primes: $(BIN)/prime_benchmark
	@./scripts/close_apps.sh
	@./$(BIN)/prime_benchmark
run-memory: $(BIN)/memory_benchmark
	@./scripts/close_apps.sh
	@./$(BIN)/memory_benchmark
run-files: $(BIN)/file_benchmark
	@./scripts/close_apps.sh
	@./$(BIN)/file_benchmark
run-graphics: $(BIN)/graphics_benchmark
	@./scripts/close_apps.sh
	@python3 scripts/run_graphics.py "$(MEMBER)" ./$(BIN)/graphics_benchmark

close-apps:
	@./scripts/close_apps.sh

summarize:
	@python3 scripts/summarize_results.py "$(MEMBER)"

clean:
	rm -rf $(BIN)
