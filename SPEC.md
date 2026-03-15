# System Monitor - Specification Document

## Table of Contents
1. [Project Overview](#project-overview)
2. [Technical Stack](#technical-stack)
3. [Architecture](#architecture)
4. [Functionality Specification](#functionality-specification)
5. [UI Specification](#ui-specification)
6. [CLI Arguments](#cli-arguments)
7. [Service/Daemon Mode](#servicedaemon-mode)
8. [Configuration](#configuration)
9. [Build Instructions](#build-instructions)
10. [File Structure](#file-structure)
11. [Acceptance Criteria](#acceptance-criteria)

---

## Project Overview

**Project name**: sys-vis (System Visualizer)  
**Type**: System monitoring daemon with CLI dashboard  
**Core functionality**: Real-time system performance monitoring including CPU, GPU, NPU, memory, disk, and network metrics with a terminal-based dashboard UI  
**Target users**: System administrators and power users who need comprehensive system monitoring  

---

## Technical Stack

| Component | Technology |
|-----------|------------|
| Language | C++17 |
| Build System | CMake 3.16+ |
| CPU/System Temps | libsensors (lm-sensors) |
| NVIDIA GPU | nvidia-smi CLI wrapper |
| AMD GPU | rocm-smi CLI wrapper |
| Rockchip GPU | sysfs (Mali-G610) |
| Rockchip NPU | sysfs (RK3588) |
| NPU Monitoring | sysfs, xrt-smi |
| UI Framework | ncursesw |

---

## Architecture

### Component Overview

```
sys-vis
├── src/
│   ├── main.cpp                 # Entry point, signal handling, daemonization
│   ├── monitor/
│   │   ├── cpu_monitor.cpp/h    # CPU usage, frequency, temperature, power
│   │   ├── gpu_monitor.cpp/h    # NVIDIA, AMD, Intel, Rockchip GPU detection & metrics
│   │   ├── npu_monitor.cpp/h    # Rockchip, AMD XDNA, Intel Movidius, generic NPU
│   │   ├── memory_monitor.cpp/h # RAM and swap usage
│   │   ├── disk_network_monitor.cpp/h # Disk I/O and network throughput
│   │   └── system_info.cpp/h    # Hostname, OS, kernel, uptime
│   ├── ui/
│   │   └── dashboard.cpp/h      # ncurses dashboard rendering
│   └── utils/
│       └── formatter.cpp/h       # Formatting utilities for display
├── include/                     # Header files
├── CMakeLists.txt               # Build configuration
└── startup.sh                   # Build/test/run script
```

### Data Flow

1. **Monitors**: Each monitor class reads from /proc, /sys, or CLI tools
2. **Dashboard**: Aggregates data from all monitors
3. **ncurses**: Renders the terminal UI
4. **Main loop**: Refreshes at configurable interval

---

## Functionality Specification

### CPU Monitoring

| Metric | Source | Description |
|--------|--------|-------------|
| Overall Usage | /proc/stat | Total CPU usage percentage |
| Per-Core Usage | /proc/stat | Individual core usage |
| Frequency | /sys/devices/system/cpu/cpuX/cpufreq/ | Current, min, max frequency |
| Temperature | libsensors | CPU package temperature |
| Power | libsensors | CPU power consumption (watts) |

### GPU Monitoring

**NVIDIA GPUs** (via nvidia-smi):
- GPU name
- Temperature (°C)
- Utilization (%)
- Memory used/total (GB)
- Power draw (W)

**AMD GPUs** (via rocm-smi):
- Temperature (°C)
- Utilization (%)
- Memory used/total (MB)
- Power draw (W)

**Intel GPUs** (via sysfs):
- Temperature (°C)
- Utilization (%)
- VRAM used (bytes)

**Rockchip Mali-G610** (via sysfs):
- GPU name (Mali-G610)
- Temperature (°C) - via thermal zones
- Utilization (%) - via devfreq load
- Frequency (MHz) - via devfreq cur_freq

### NPU Monitoring

**Supported NPU Types**:
- Rockchip NPU (via /dev/rknpu_dev or sysfs)
- AMD XDNA NPU (via xrt-smi)
- Intel Movidius (via sysfs)
- Generic NPUs (via /sys/class/accel)

**Rockchip NPU** (RK3588):
- Temperature (°C) - via thermal zones
- Frequency (MHz) - via devfreq

| Metric | Source | Description |
|--------|--------|-------------|
| Temperature | sysfs, xrt-smi | NPU temperature |
| Utilization | sysfs | NPU usage percentage |
| Memory | sysfs | NPU memory usage |

### Memory Monitoring

| Metric | Source | Description |
|--------|--------|-------------|
| Total RAM | /proc/meminfo | Total system memory |
| Used/Available | /proc/meminfo | Used and available memory |
| Swap Total/Used | /proc/meminfo | Swap space usage |

### Disk Monitoring

| Metric | Source | Description |
|--------|--------|-------------|
| Per-Device Stats | /proc/diskstats | Read/write sectors |
| Disk Usage | /sys/block/*/size | Total disk size |
| I/O Speed | Calculated | Read/write bytes/sec |

### Network Monitoring

| Metric | Source | Description |
|--------|--------|-------------|
| Per-Interface | /proc/net/dev | RX/TX bytes |
| Throughput | Calculated | Upload/download speed |

---

## UI Specification

### Dashboard Layout

```
┌──────────────────────────────────────────────────────────────────┐
│  System Monitor: hostname           OS | Kernel Version        │
│  Uptime: Xd Xh Xm | CPU: Intel(R) Core(TM) i7-9700K            │
├──────────────────────────────────────────────────────────────────┤
│  CPU  Usage: 45.2%  Cores: 8  Freq: 3.6 GHz  Temp: 58°C  Power: 45W │
│        C0:45% C1:52% C2:38% C3:61% C4:42% C5:55% C6:33% C7:48%    │
├──────────────────────────────────────────────────────────────────┤
│  GPU  NVIDIA GeForce RTX 3080  Temp: 62°C  Use: 78%  Mem: 8/10GB │
│       Power: 180W                                                  │
│       AMD Radeon RX 6800 XT        Temp: 55°C  Use: 45%           │
├──────────────────────────────────────────────────────────────────┤
│  NPU  AMD XDNA NPU                Temp: 48°C  Use: 12%           │
├──────────────────────────────────────────────────────────────────┤
│  MEM  RAM: 16/32 GB (50.0%)                                         │
│       Swap: 2/8 GB (25.0%)                                         │
├──────────────────────────────────────────────────────────────────┤
│  DISK sda: 250/500 GB (50%)  R: 50 MB/s  W: 30 MB/s              │
│       nvme0: 100/500 GB (20%)  R: 0 B/s   W: 0 B/s               │
├──────────────────────────────────────────────────────────────────┤
│  NET  eth0: ↓ 5.6 MB/s  ↑ 1.2 MB/s                               │
│       wlan0: ↓ 0.3 MB/s  ↑ 0.1 MB/s                              │
├──────────────────────────────────────────────────────────────────┤
│  Refresh: 1.0s | Press 'q' to quit                                 │
└──────────────────────────────────────────────────────────────────┘
```

### Color Coding

| Color | Meaning | Threshold |
|-------|---------|-----------|
| Green | Normal/Good | < 50% usage, < 60°C |
| Yellow | Warning | 50-80% usage, 60-80°C |
| Red | Critical | > 80% usage, > 80°C |

### Controls

- `q` or `Q`: Quit application
- Automatic refresh at configured interval

---

## CLI Arguments

```
Usage: sys-vis [OPTIONS]

Options:
  -d              Run as daemon (background service)
  -r <seconds>   Refresh rate in seconds (default: 1.0)
  -h              Show this help message

Examples:
  sys-vis              # Run interactively with 1s refresh
  sys-vis -r 0.5       # Run with 0.5s refresh
  sys-vis -d -r 2      # Run as daemon with 2s refresh
  sys-vis -h           # Show help
```

---

## Service/Daemon Mode

### Starting as Daemon

```bash
# Basic daemon
./sys-vis -d

# Daemon with custom refresh
./sys-vis -d -r 2
```

### Signal Handling

| Signal | Action |
|--------|--------|
| SIGINT | Clean shutdown (Ctrl+C) |
| SIGTERM | Clean shutdown |
| SIGHUP | Reload configuration (future) |

### Daemon Behavior

1. Forks to background on startup
2. Changes working directory to /
3. Redirects stdin/stdout/stderr to /dev/null
4. Runs until terminated or q pressed in any terminal

---

## Configuration

### Hardcoded Defaults

| Parameter | Default |
|-----------|---------|
| Refresh Rate | 1.0 seconds |
| Warning Threshold | 50% / 60°C |
| Critical Threshold | 80% / 80°C |

### Future Configuration (Not Implemented)

- Config file at ~/.config/sys-vis.conf
- Temperature threshold customization
- Per-monitor enable/disable

---

## Build Instructions

### Dependencies

**Required**:
- C++17 compiler (g++ or clang++)
- CMake 3.16+
- libsensors4-dev (lm-sensors)
- libncursesw5-dev

**Optional** (for additional monitoring):
- nvidia-smi (NVIDIA GPU support)
- rocm-smi (AMD GPU support)
- xrt-smi (AMD XDNA NPU support)

### Install Dependencies

```bash
# Debian/Ubuntu
sudo apt-get update
sudo apt-get install g++ cmake libsensors4-dev libncursesw5-dev

# Optional: for GPU/NPU support
sudo apt-get install nvidia-utils-525  # or your driver version
sudo apt-get install rocm-smi
```

### Build Steps

```bash
# Using the startup script (recommended)
./startup.sh build

# Run tests
./startup.sh test

# Manual build
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# Run unit tests only
cd build && ctest --output-on-failure
./build/test-formatter
```

---

## File Structure

```
sys-vis/
├── SPEC.md                 # This specification document
├── README.md               # Quickstart guide
├── AGENTS.md               # Documentation for AI agents
├── CMakeLists.txt          # CMake build configuration
├── startup.sh              # Build/test/run script
├── tests/                  # Unit tests (Catch2)
│   ├── formatter_test.cpp
│   └── catch_amalgamated.*
├── include/
│   ├── monitor/
│   │   ├── cpu_monitor.h
│   │   ├── gpu_monitor.h
│   │   ├── npu_monitor.h
│   │   ├── memory_monitor.h
│   │   ├── disk_network_monitor.h
│   │   └── system_info.h
│   ├── ui/
│   │   └── dashboard.h
│   └── utils/
│       └── formatter.h
└── src/
    ├── main.cpp
    ├── monitor/
    │   ├── cpu_monitor.cpp
    │   ├── gpu_monitor.cpp
    │   ├── npu_monitor.cpp
    │   ├── memory_monitor.cpp
    │   ├── disk_network_monitor.cpp
    │   └── system_info.cpp
    ├── ui/
    │   └── dashboard.cpp
    └── utils/
        └── formatter.cpp
```

---

## Acceptance Criteria

1. ✅ Application compiles without errors
2. ✅ Displays CPU usage, temperature, frequency, and power
3. ✅ Detects and displays NVIDIA GPU metrics (if present)
4. ✅ Detects and displays AMD GPU metrics (if present)
5. ✅ Detects and displays Intel GPU metrics (if present)
6. ✅ Detects and displays NPU metrics (if present)
7. ✅ Shows memory and swap usage
8. ✅ Shows disk I/O and usage
9. ✅ Shows network throughput
10. ✅ Dashboard updates in real-time
11. ✅ Can run as daemon/service
12. ✅ Supports configurable refresh rate
