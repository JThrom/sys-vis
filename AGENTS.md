# AGENTS.md - Documentation for AI Agents

This file provides context for AI agents working on the sys-vis project.

## Project Context

**sys-vis** is a C++17 system monitoring application that provides real-time visualization of system metrics (CPU, GPU, NPU, memory, disk, network) in a terminal dashboard.

## Build Commands

```bash
# Using startup.sh (recommended)
./startup.sh build     # Build
./startup.sh test      # Run unit tests + integration test
./startup.sh run       # Run interactively
./startup.sh daemon    # Run as daemon
./startup.sh clean     # Clean build artifacts

# Manual build
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# Run manually
./build/sys-vis              # Interactive mode
./build/sys-vis -r 0.5       # With 0.5s refresh rate
./build/sys-vis -d           # Daemon mode

# Run unit tests only
cd build && ctest --output-on-failure
./build/test-formatter       # Run unit tests directly
```

## Dependencies

Required:
- g++ (C++17)
- cmake
- libsensors4-dev
- libncursesw5-dev

Optional (for hardware support):
- nvidia-smi
- rocm-smi
- xrt-smi

## Key Files and Their Purposes

### Build System
- **CMakeLists.txt**: Main build configuration. Add new source files here.
- **startup.sh**: Convenience script for building, testing, and running.

### Monitors (src/monitor/)
Each monitor class handles a specific subsystem:

| File | Purpose |
|------|---------|
| cpu_monitor.cpp | Reads /proc/stat, libsensors for CPU metrics |
| gpu_monitor.cpp | Detects and reads NVIDIA/AMD/Intel GPUs via CLI/sysfs |
| npu_monitor.cpp | Detects AMD XDNA, Intel Movidius, generic NPUs |
| memory_monitor.cpp | Reads /proc/meminfo for RAM/swap |
| disk_network_monitor.cpp | Reads /proc/diskstats and /proc/net/dev |
| system_info.cpp | Hostname, OS, kernel, uptime |

### UI (src/ui/)
- **dashboard.cpp**: ncurses rendering. Modify layout here.

### Utilities (src/utils/)
- **formatter.cpp**: Output formatting (bytes, speeds, percents, temps)

### Entry Point
- **src/main.cpp**: Main loop, signal handling, daemonization

## Code Style Guidelines

### General
- C++17 standard
- No comments unless explicitly requested
- Use standard library containers (vector, string, map)
- Header guards with `#pragma once`

### Imports
- Use forward declarations where possible in headers
- Order: project headers, standard library, system headers
- Example: `#include "ui/dashboard.h"`, `#include <string>`, `#include <unistd.h>`

### Naming Conventions
- **Classes**: PascalCase (e.g., `CPUMonitor`, `Dashboard`)
- **Structs**: PascalCase (e.g., `CPUInfo`, `GPUInfo`)
- **Methods/Functions**: camelCase (e.g., `getInfo()`, `readUsage()`)
- **Variables**: camelCase (e.g., `usagePercent`, `coreCount`)
- **Private members**: camelCase with trailing underscore allowed (e.g., `core_count_`)
- **Constants**: UPPER_SNAKE_CASE or camelCase with `k` prefix (e.g., `kMaxRetries`)
- **Enums**: PascalCase, values UPPER_SNAKE_CASE or PascalCase

### Class Structure
- Use `public`/`private` sections (in that order)
- Prefer initialization lists in constructors
- Use `= default` or `= delete` for special member functions

### Types
- Use `int` for general integers, `uint64_t` for file sizes/times
- Use `double` for percentages, temperatures, frequencies
- Use `std::string` for strings, avoid `char*` or `C-style` strings
- Use `std::vector<T>` for dynamic arrays
- Use `size_t` for container indices and sizes

### Formatting
- Indentation: 4 spaces (no tabs)
- Line length: ~100 characters max
- Braces: K&R style (opening brace on same line)
- Spaces around operators: `a + b`, not `a+b`
- No spaces after function names: `foo()`, not `foo ()`
- Pointer/reference: `int* ptr` or `int& ref`

### Error Handling
- Check file streams with `is_open()` before reading
- Use early returns for error conditions
- Log errors but continue operation when possible
- No exceptions (project doesn't use exception handling)

### Control Flow
- Prefer early returns over nested conditions
- Use `switch` for enum/string comparisons
- Avoid `goto` statements
- Use range-based for loops: `for (const auto& gpu : gpus) { ... }`

### Performance
- Use `std::move()` for rvalue references
- Reserve vector capacity when size is known
- Use `static_cast<T>()` for explicit conversions

## Common Tasks

### Adding a New Monitor
1. Create header in `include/monitor/`
2. Create implementation in `src/monitor/`
3. Add source file to CMakeLists.txt
4. Add include and instance to `include/ui/dashboard.h`
5. Add draw method and call in `src/ui/dashboard.cpp`

### Adding CLI Arguments
Edit `src/main.cpp` - uses getopt.h for argument parsing.

### Modifying the Dashboard Layout
Edit row numbers in `src/ui/dashboard.cpp` draw methods. Each section starts at a specific row:
- Header: rows 0-2
- CPU: row 3
- GPU: row 5
- NPU: row 7
- Memory: row 10
- Disk: row 12
- Network: row 15
- Footer: height-1

### Color Scheme
Colors are defined in Dashboard constructor using ncurses init_pair:
- Pair 1: Green (normal)
- Pair 2: Yellow (warning)
- Pair 3: Red (critical)
- Pair 4: Cyan (headers)
- Pair 5: Magenta (special)

## Important Implementation Notes

- **Sensors**: cpu_monitor.cpp uses `sensors_init(nullptr)` at startup and `sensors_cleanup()` at shutdown.
- **GPU Detection**: gpu_monitor.cpp checks for CLI tools (nvidia-smi, rocm-smi) and sysfs entries.
- **NPU Detection**: npu_monitor.cpp checks multiple paths in /sys/class/accel for generic NPUs.
- **Network Monitoring**: Excludes loopback (lo), docker (docker*), virtual ethernet (veth*), and bridges (br*).
- **Timing**: Network and disk I/O speeds are calculated using timestamps between updates.
- **ncurses**: Must call `endwin()` in destructor to restore terminal state.
- **Signal Handling**: Main sets up SIGINT/SIGTERM/SIGHUP handlers that set `running = 0`.
- **Daemon Mode**: Double-fork pattern in `daemonize()` function.
