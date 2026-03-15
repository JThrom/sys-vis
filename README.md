# sys-vis - System Visualizer

A real-time system monitoring dashboard for Linux that displays CPU, GPU, NPU, memory, disk, and network metrics in the terminal.

## Features

- **CPU Monitoring**: Usage, per-core stats, frequency, temperature, power
- **GPU Monitoring**: NVIDIA (nvidia-smi), AMD (rocm-smi), Intel (sysfs)
- **NPU Monitoring**: AMD XDNA, Intel Movidius, generic NPUs
- **Memory**: RAM and swap usage
- **Disk**: I/O speeds and usage
- **Network**: Per-interface throughput
- **Color-coded**: Green (normal), Yellow (warning), Red (critical)

## Quickstart

```bash
# Install dependencies
sudo apt-get install g++ cmake libsensors4-dev libncursesw5-dev

# Build
./startup.sh build

# Run
./startup.sh run
```

## Requirements

### Required Dependencies

| Package | Description |
|---------|-------------|
| g++ | C++17 compiler |
| cmake | Build system |
| libsensors4-dev | CPU/system temperatures |
| libncursesw5-dev | Terminal UI |

Install with:
```bash
sudo apt-get install g++ cmake libsensors4-dev libncursesw5-dev
```

### Optional Dependencies

| Package | Hardware Support |
|---------|-----------------|
| nvidia-smi | NVIDIA GPUs |
| rocm-smi | AMD GPUs |
| xrt-smi | AMD XDNA NPUs |

## Usage

### Interactive Mode

```bash
# Default (1 second refresh)
./build/sys-vis

# Custom refresh rate
./build/sys-vis -r 0.5
```

### Daemon/Service Mode

```bash
# Run as background service
./build/sys-vis -d

# Daemon with custom refresh
./build/sys-vis -d -r 2
```

### Options

```
-d              Run as daemon (background service)
-r <seconds>   Refresh rate (default: 1.0)
-h              Show help
```

## startup.sh Commands

| Command | Description |
|---------|-------------|
| `./startup.sh build` | Build the project |
| `./startup.sh test` | Run unit tests + integration test |
| `./startup.sh run` | Run interactively |
| `./startup.sh daemon` | Run as service |
| `./startup.sh clean` | Clean build artifacts |

### Examples

```bash
# Build and run
./startup.sh build && ./startup.sh run

# Run with 0.5s refresh
./startup.sh run -r 0.5

# Run as daemon with 2s refresh
./startup.sh daemon -r 2
```

## Dashboard UI

```
┌──────────────────────────────────────────────────────────────────┐
│  System Monitor: hostname           OS | Kernel Version        │
│  Uptime: Xd Xh Xm | CPU: Intel(R) Core(TM) i7-9700K            │
├──────────────────────────────────────────────────────────────────┤
│  CPU  Usage: 45.2%  Cores: 8  Freq: 3.6 GHz  Temp: 58°C  Power: 45W │
├──────────────────────────────────────────────────────────────────┤
│  GPU  NVIDIA GeForce RTX 3080  Temp: 62°C  Use: 78%  Mem: 8/10GB │
├──────────────────────────────────────────────────────────────────┤
│  NPU  AMD XDNA NPU                Temp: 48°C  Use: 12%           │
├──────────────────────────────────────────────────────────────────┤
│  MEM  RAM: 16/32 GB (50.0%)                                         │
│       Swap: 2/8 GB (25.0%)                                         │
├──────────────────────────────────────────────────────────────────┤
│  DISK sda: 250/500 GB (50%)  R: 50 MB/s  W: 30 MB/s              │
├──────────────────────────────────────────────────────────────────┤
│  NET  eth0: ↓ 5.6 MB/s  ↑ 1.2 MB/s                               │
├──────────────────────────────────────────────────────────────────┤
│  Refresh: 1.0s | Press 'q' to quit                                 │
└──────────────────────────────────────────────────────────────────┘
```

## Controls

- `q` or `Q` - Quit application

## Color Legend

| Color | Meaning |
|-------|---------|
| Green | Normal (< 50% usage, < 60°C) |
| Yellow | Warning (50-80% usage, 60-80°C) |
| Red | Critical (> 80% usage, > 80°C) |

## Building Manually

```bash
# Create build directory
mkdir -p build
cd build

# Configure
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
make -j$(nproc)

# Run
./sys-vis
```

## Troubleshooting

### "No GPU detected"
- Install nvidia-smi for NVIDIA GPUs
- Install rocm-smi for AMD GPUs

### "No NPU detected"
- Check if NPU is recognized: `ls /sys/class/accel/`
- Install xrt-smi for AMD XDNA NPUs

### Terminal display issues
- Ensure terminal supports ncurses
- Try resizing terminal window

## Project Structure

```
sys-vis/
├── SPEC.md          # Detailed specification
├── README.md        # This file
├── AGENTS.md        # Developer documentation
├── CMakeLists.txt   # Build configuration
├── startup.sh       # Build/run script
├── include/         # Header files
└── src/             # Source code
```

## License

MIT License
