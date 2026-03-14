# AGENTS.md - Documentation for AI Agents

This file provides context for AI agents working on the sys-vis project.

## Project Context

**sys-vis** is a C++17 system monitoring application that provides real-time visualization of system metrics (CPU, GPU, NPU, memory, disk, network) in a terminal dashboard.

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

## Build Commands

```bash
# Using startup.sh (recommended)
./startup.sh build     # Build
./startup.sh test      # Quick test
./startup.sh run       # Run interactively
./startup.sh daemon   # Run as daemon

# Manual
mkdir -p build && cd build
cmake .. && make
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

## Important Implementation Notes

1. **Sensors**: cpu_monitor.cpp uses libsensors_init(nullptr) at startup and sensors_cleanup() at shutdown.

2. **GPU Detection**: gpu_monitor.cpp checks for CLI tools (nvidia-smi, rocm-smi) and sysfs entries.

3. **NPU Detection**: npu_monitor.cpp checks multiple paths in /sys/class/accel for generic NPUs.

4. **Network Monitoring**: Excludes loopback (lo), docker (docker*), virtual ethernet (veth*), and bridges (br*).

5. **Timing**: Network and disk I/O speeds are calculated using timestamps between updates.

6. **ncurses**: Must call endwin() in destructor to restore terminal state.

## Code Style

- C++17 standard
- No comments unless requested
- Use standard library containers (vector, string)
- Header guards with #pragma once
- Classes with public/private sections
