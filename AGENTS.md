# AGENTS.md - Documentation for AI Agents

This file provides context for AI agents working on the sys-vis project.

## Project Context

**sys-vis** is a C++17 system monitoring application that provides real-time visualization of system metrics (CPU, GPU, NPU, memory, disk, network) in a terminal dashboard. Designed for Linux systems with focus on Rockchip RK3588-based devices (e.g., Radxa Rock 5B Plus).

## Build Commands

```bash
# Using startup.sh (recommended)
./startup.sh build     # Build
./startup.sh test      # Run quick test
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

# Run unit tests
cd build && ctest --output-on-failure
```

## Dependencies

Required:
- g++ (C++17)
- cmake
- libsensors4-dev
- libncursesw5-dev

Optional (for hardware support):
- nvidia-smi (NVIDIA GPUs)
- rocm-smi (AMD GPUs)
- xrt-smi (AMD XDNA NPUs)

## Key Files and Their Purposes

### Build System
- **CMakeLists.txt**: Main build configuration. Add new source files here.
- **startup.sh**: Convenience script for building, testing, and running.

### Monitors (src/monitor/)
Each monitor class handles a specific subsystem:

| File | Purpose |
|------|---------|
| cpu_monitor.cpp | Reads /proc/stat, libsensors for CPU metrics |
| gpu_monitor.cpp | Detects and reads NVIDIA/AMD/Intel/Rockchip GPUs via CLI/sysfs |
| npu_monitor.cpp | Detects Rockchip NPU, AMD XDNA, Intel Movidius, generic NPUs |
| memory_monitor.cpp | Reads /proc/meminfo for RAM/swap |
| disk_network_monitor.cpp | Reads /proc/diskstats and /proc/net/dev |
| system_info.cpp | Hostname, OS, kernel, uptime |

### UI (src/ui/)
- **dashboard.cpp**: ncurses rendering. Modify layout here.

### Utilities (src/utils/)
- **formatter.cpp**: Output formatting (bytes, speeds, percents, temps)

### Entry Point
- **src/main.cpp**: Main loop, signal handling, daemonization

## Hardware Support Details

### CPU Monitoring
- **Source**: `/proc/stat`, libsensors
- **Metrics**: Usage (overall + per-core), temperature, frequency, power
- **Implementation**: Uses `sensors_init()`/`sensors_cleanup()` from libsensors

### GPU Monitoring

#### Rockchip Mali-G610 (RK3588)
- **Detection**: Checks `/sys/class/drm/card0/device/uevent` for `DRIVER=rockchip`
- **Temperature**: `/sys/class/thermal/thermal_zone*/temp`
- **Frequency**: `/sys/devices/platform/fb000000.gpu/devfreq/fb000000.gpu/cur_freq`
- **Usage**: `/sys/devices/platform/fb000000.gpu/devfreq/fb000000.gpu/load` (format: `XX@YYYHz`)
- **Max Frequency**: 1000MHz (1GHz)

#### NVIDIA GPUs
- **Detection**: `/usr/bin/nvidia-smi`
- **Metrics**: Name, temp, utilization, memory, power
- **Command**: `nvidia-smi --query-gpu=name,temperature.gpu,utilization.gpu,memory.used,memory.total,power.draw`

#### AMD GPUs
- **Detection**: `/usr/bin/rocm-smi`
- **Metrics**: Temperature, utilization, memory, power

#### Intel GPUs
- **Source**: `/sys/class/drm/card0/device/`
- **Metrics**: Temperature, utilization, VRAM

### NPU Monitoring

#### Rockchip NPU (RK3588)
- **Detection**: `/dev/rknpu_dev` or `/sys/bus/platform/devices/*npu*`
- **Temperature**: `/sys/class/thermal/thermal_zone*/temp`
- **Frequency**: `/sys/bus/platform/devices/fdab0000.npu/devfreq/fdab0000.npu/cur_freq`

#### AMD XDNA NPU
- **Tools**: xrt-smi

#### Intel Movidius
- **Source**: `/dev/vaccel`, `/sys/class/movidius-ncs/`

## Code Style Guidelines

### General
- C++17 standard
- No comments unless explicitly requested
- Use standard library containers (vector, string, map)
- Header guards with `#pragma once`

### Naming Conventions
- **Classes**: PascalCase (e.g., `CPUMonitor`, `Dashboard`)
- **Structs**: PascalCase (e.g., `CPUInfo`, `GPUInfo`)
- **Methods/Functions**: camelCase (e.g., `getInfo()`, `readUsage()`)
- **Variables**: camelCase (e.g., `usagePercent`, `coreCount`)
- **Private members**: camelCase with trailing underscore allowed
- **Enums**: PascalCase, values PascalCase

### Class Structure
- Use `public`/`private` sections (in that order)
- Prefer initialization lists in constructors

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
Edit row numbers in `src/ui/dashboard.cpp` draw methods:
- Header: rows 0-2
- CPU: row 3
- GPU: row 5
- NPU: row 7
- Memory: row 10
- Disk: row 12
- Network: row 15
- Footer: height-1

### Color Scheme
- Pair 1: Green (normal)
- Pair 2: Yellow (warning)
- Pair 3: Red (critical)
- Pair 4: Cyan (headers)
- Pair 5: Magenta (special)

## Important Implementation Notes

1. **Sensors**: cpu_monitor.cpp uses `sensors_init(nullptr)` at startup and `sensors_cleanup()` at shutdown.

2. **GPU Detection**: gpu_monitor.cpp checks for CLI tools (nvidia-smi, rocm-smi) and sysfs entries. Rockchip GPU is detected via DRM uevent.

3. **NPU Detection**: npu_monitor.cpp checks `/dev/rknpu_dev` and `/sys/bus/platform/devices/*npu*` for Rockchip NPU.

4. **Network Monitoring**: Excludes loopback (lo), docker (docker*), virtual ethernet (veth*), and bridges (br*).

5. **Timing**: Network and disk I/O speeds are calculated using timestamps between updates.

6. **ncurses**: Must call `endwin()` in destructor to restore terminal state.

7. **Signal Handling**: Main sets up SIGINT/SIGTERM/SIGHUP handlers that set `running = 0`.

8. **Daemon Mode**: Double-fork pattern in `daemonize()` function.

## Target Hardware

Primary target: **Radxa Rock 5B Plus** (RK3588)
- 8-core ARM CPU (4x Cortex-A76 + 4x Cortex-A55)
- Mali-G610 GPU
- Rockchip NPU (6 TOPS)
- Up to 32GB RAM

## Troubleshooting

- "No GPU detected" on Rockchip: Check `/sys/class/drm/card0/device/uevent` exists
- "No NPU detected": Check `/dev/rknpu_dev` or `/sys/bus/platform/devices/fdab0000.npu/`
- GPU usage shows 0: Check `/sys/devices/platform/fb000000.gpu/devfreq/fb000000.gpu/load`
