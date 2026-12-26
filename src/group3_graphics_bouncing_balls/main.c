#define _POSIX_C_SOURCE 200809L
#include <SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { WIDTH = 1280, HEIGHT = 720, TRIAL_SECONDS = 5, TRIALS = 5 };
typedef struct { float x, y, vx, vy; } Ball;
#ifdef _WIN32
#define RUN_COMMAND _popen
#define CLOSE_COMMAND _pclose
#else
#define RUN_COMMAND popen
#define CLOSE_COMMAND pclose
#endif

static uint32_t rng_state = 0x5eed1234u;
static uint32_t next_random(void) {
    rng_state = rng_state * 1664525u + 1013904223u;
    return rng_state;
}

static void append_text(char *destination, size_t capacity, const char *text) {
    size_t used = strlen(destination);
    if (used && used + 2 < capacity) {
        destination[used++] = ';';
        destination[used++] = ' ';
    }
    while (*text && used + 1 < capacity) {
        char ch = *text++;
        if (ch == '\n' || ch == '\r') ch = ' ';
        if (ch == ',') ch = ' ';
        destination[used++] = ch;
    }
    destination[used] = '\0';
}

#if defined(__linux__)
/* WSL kernels report "microsoft" in their release string. */
static int running_under_wsl(void) {
    FILE *file = fopen("/proc/sys/kernel/osrelease", "r");
    if (!file) return 0;
    char release[256] = {0};
    int wsl = fgets(release, sizeof release, file) &&
              (strstr(release, "microsoft") || strstr(release, "Microsoft") || strstr(release, "WSL"));
    fclose(file);
    return wsl;
}
#endif

/* GL_RENDERER string of the OpenGL context SDL's renderer is using, e.g.
   "D3D12 (Intel(R) UHD Graphics)" or "llvmpipe (LLVM ...)". Empty when the
   renderer backend is not OpenGL (Metal, Direct3D) or the query fails. */
#if defined(_WIN32)
#define GPU_GL_API __stdcall
#else
#define GPU_GL_API
#endif
typedef const unsigned char *(GPU_GL_API *GetStringFunction)(unsigned int);
enum { GPU_GL_RENDERER = 0x1F01 };

static void get_gl_renderer(char *renderer, size_t capacity) {
    renderer[0] = '\0';
    if (!SDL_GL_GetCurrentContext()) return;
    void *address = SDL_GL_GetProcAddress("glGetString");
    if (!address) return;
    GetStringFunction get_string;
    memcpy(&get_string, &address, sizeof get_string);
    const unsigned char *name = get_string(GPU_GL_RENDERER);
    if (name) append_text(renderer, capacity, (const char *)name);
}

static int is_software_renderer(const char *name) {
    return strstr(name, "llvmpipe") || strstr(name, "softpipe") || strstr(name, "swrast") ||
           strstr(name, "Software Rasterizer") || strstr(name, "GDI Generic");
}

static void get_installed_gpus(char *gpus, size_t capacity) {
    const char *command;
#if defined(_WIN32)
    command = "powershell.exe -NoProfile -Command \"(Get-CimInstance Win32_VideoController).Name\"";
#elif defined(__APPLE__)
    command = "system_profiler SPDisplaysDataType 2>/dev/null | awk -F': ' '/Chipset Model:/ {print $2}'";
#else
    if (running_under_wsl())
        /* WSL exposes no PCI GPUs; ask Windows through WSL interop instead. */
        command = "{ powershell.exe -NoProfile -Command '(Get-CimInstance Win32_VideoController).Name' || "
                  "/mnt/c/Windows/System32/WindowsPowerShell/v1.0/powershell.exe -NoProfile -Command '(Get-CimInstance Win32_VideoController).Name'; } 2>/dev/null";
    else
        command = "lspci 2>/dev/null | grep -E 'VGA compatible controller|3D controller|Display controller' | sed -E 's/^[^:]*: (VGA compatible controller|3D controller|Display controller): //'";
#endif
    FILE *pipe = RUN_COMMAND(command, "r");
    if (!pipe) {
        snprintf(gpus, capacity, "unavailable");
        return;
    }
    char line[512];
    while (fgets(line, sizeof line, pipe)) {
        char *start = line;
        while (*start == ' ' || *start == '\t') ++start;
        char *end = start + strlen(start);
        while (end > start && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' ')) --end;
        *end = '\0';
        if (*start) append_text(gpus, capacity, start);
    }
    int status = CLOSE_COMMAND(pipe);
    if (!gpus[0] || status != 0) {
        if (!gpus[0]) snprintf(gpus, capacity, "unavailable");
    }
}

#if defined(__linux__)
static const char *linux_active_gpu_vendor(void) {
    FILE *maps = fopen("/proc/self/maps", "r");
    if (!maps) return "unknown";
    char line[2048];
    int intel = 0, nvidia = 0, amd = 0, software = 0;
    while (fgets(line, sizeof line, maps)) {
        if (strstr(line, "libnvidia") || strstr(line, "nvidia_drv")) nvidia = 1;
        if (strstr(line, "iris_dri") || strstr(line, "i965_dri") || strstr(line, "crocus_dri")) intel = 1;
        if (strstr(line, "radeonsi_dri") || strstr(line, "amdgpu")) amd = 1;
        if (strstr(line, "llvmpipe") || strstr(line, "swrast")) software = 1;
    }
    fclose(maps);
    if (nvidia) return "NVIDIA";
    if (intel) return "Intel";
    if (amd) return "AMD";
    if (software) return "software renderer";
    return "unknown";
}

static const char *find_gpu_for_vendor(const char *gpus, const char *vendor) {
    const char *match = strstr(gpus, vendor);
    if (!match) return "unknown";
    const char *start = match;
    while (start > gpus && start[-1] != ';') --start;
    while (*start == ' ') ++start;
    const char *end = strchr(start, ';');
    size_t length = end ? (size_t)(end - start) : strlen(start);
    static char selected[512];
    if (length >= sizeof selected) length = sizeof selected - 1;
    memcpy(selected, start, length);
    selected[length] = '\0';
    return selected;
}

static int get_glx_renderer(char *renderer, size_t capacity) {
    const char *command = "glxinfo -B 2>/dev/null | grep 'OpenGL renderer string:' | sed 's/.*OpenGL renderer string: //'";
    FILE *pipe = RUN_COMMAND(command, "r");
    if (!pipe) return 0;
    char line[512];
    int found = 0;
    if (fgets(line, sizeof line, pipe)) {
        char *start = line;
        while (*start == ' ' || *start == '\t') ++start;
        char *end = start + strlen(start);
        while (end > start && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' ')) --end;
        *end = '\0';
        if (*start) {
            snprintf(renderer, capacity, "%s", start);
            found = 1;
        }
    }
    CLOSE_COMMAND(pipe);
    return found;
}
#endif

static void get_active_gpu(const char *gpus, char *active, size_t capacity) {
    char gl_renderer[256];
    get_gl_renderer(gl_renderer, sizeof gl_renderer);
    if (gl_renderer[0]) {
        if (is_software_renderer(gl_renderer))
            snprintf(active, capacity, "software renderer (%s)", gl_renderer);
        else
            snprintf(active, capacity, "%s", gl_renderer);
        return;
    }
#if defined(__linux__)
    const char *vendor = linux_active_gpu_vendor();
    if (strcmp(vendor, "unknown") == 0) {
        if (get_glx_renderer(active, capacity)) return;
    }
    if (strcmp(vendor, "unknown") == 0 || strcmp(vendor, "software renderer") == 0) {
        snprintf(active, capacity, "%s", vendor);
        return;
    }
    snprintf(active, capacity, "%s", find_gpu_for_vendor(gpus, vendor));
#else
    if (strcmp(gpus, "unavailable") != 0 && !strchr(gpus, ';'))
        snprintf(active, capacity, "%s", gpus);
    else
        snprintf(active, capacity, "OS-selected; SDL2 cannot identify the active adapter");
#endif
}

int main(void) {
    const int counts[] = {100, 1000, 10000};
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError()); return 1;
    }
    SDL_Window *window = SDL_CreateWindow("Bouncing Balls Benchmark - 1280x720",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, SDL_WINDOW_SHOWN);
    if (!window) { fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError()); SDL_Quit(); return 1; }
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        fprintf(stderr, "Accelerated renderer unavailable: %s\n", SDL_GetError());
        SDL_DestroyWindow(window); SDL_Quit(); return 1;
    }
    SDL_RendererInfo renderer_info = {0};
    const char *renderer_backend = "unknown";
    if (SDL_GetRendererInfo(renderer, &renderer_info) == 0 && renderer_info.name)
        renderer_backend = renderer_info.name;
    char installed_gpus[1024] = {0};
    char active_gpu[512] = {0};
    get_installed_gpus(installed_gpus, sizeof installed_gpus);
    get_active_gpu(installed_gpus, active_gpu, sizeof active_gpu);
    if (strncmp(active_gpu, "software renderer", 17) == 0)
        fprintf(stderr, "WARNING: OpenGL is rendering on the CPU (%s); FPS will not measure the GPU.\n"
                        "On WSL, run: export GALLIUM_DRIVER=d3d12\n", active_gpu);
    printf("# sdl_renderer_backend,%s\n", renderer_backend);
    puts("program,balls,trial,seconds,frames,fps,sdl_renderer_backend,installed_gpus,active_gpu");
    fflush(stdout);
    for (size_t s = 0; s < sizeof counts / sizeof counts[0]; ++s) {
        int n = counts[s];
        Ball *balls = malloc((size_t)n * sizeof *balls);
        if (!balls) { perror("malloc"); SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit(); return 1; }
        for (int trial = 1; trial <= TRIALS; ++trial) {
            rng_state = 0x5eed1234u;
            for (int i = 0; i < n; ++i) {
                balls[i].x = (float)(next_random() % WIDTH);
                balls[i].y = (float)(next_random() % HEIGHT);
                balls[i].vx = (float)((int)(next_random() % 201) - 100) / 50.0f;
                balls[i].vy = (float)((int)(next_random() % 201) - 100) / 50.0f;
            }
            uint64_t frames = 0;
            uint64_t start = SDL_GetPerformanceCounter();
            double duration = (double)TRIAL_SECONDS * SDL_GetPerformanceFrequency();
            int running = 1;
            while (running && (double)(SDL_GetPerformanceCounter() - start) < duration) {
                SDL_Event event;
                while (SDL_PollEvent(&event))
                    if (event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)) running = 0;
                for (int i = 0; i < n; ++i) {
                    balls[i].x += balls[i].vx; balls[i].y += balls[i].vy;
                    if (balls[i].x < 0 || balls[i].x >= WIDTH) { balls[i].vx = -balls[i].vx; balls[i].x += balls[i].vx; }
                    if (balls[i].y < 0 || balls[i].y >= HEIGHT) { balls[i].vy = -balls[i].vy; balls[i].y += balls[i].vy; }
                }
                SDL_SetRenderDrawColor(renderer, 12, 16, 28, 255); SDL_RenderClear(renderer);
                SDL_SetRenderDrawColor(renderer, 90, 210, 255, 255);
                for (int i = 0; i < n; ++i) SDL_RenderDrawPoint(renderer, (int)balls[i].x, (int)balls[i].y);
                SDL_RenderPresent(renderer); ++frames;
            }
            double elapsed = (double)(SDL_GetPerformanceCounter() - start) / SDL_GetPerformanceFrequency();
            printf("bouncing_balls,%d,%d,%.6f,%llu,%.6f,%s,\"%s\",\"%s\"\n", n, trial, elapsed,
                   (unsigned long long)frames, elapsed > 0 ? (double)frames / elapsed : 0.0,
                   renderer_backend, installed_gpus, active_gpu);
            fflush(stdout);
            if (!running) break;
            SDL_Delay(500);
        }
        free(balls);
    }
    SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit();
    return 0;
}
