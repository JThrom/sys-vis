#!/bin/bash

set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$PROJECT_DIR/build"

echo "=== System Monitor Build Script ==="
echo "Project directory: $PROJECT_DIR"
echo ""

# Check for dependencies
check_deps() {
    echo "Checking dependencies..."
    
    MISSING=()
    
    if ! command -v g++ &> /dev/null; then
        MISSING+=("g++")
    fi
    
    if ! command -v cmake &> /dev/null; then
        MISSING+=("cmake")
    fi
    
    # Check for libsensors header (more reliable than pkg-config)
    if ! [ -f /usr/include/sensors/sensors.h ] && ! [ -f /usr/local/include/sensors/sensors.h ]; then
        MISSING+=("libsensors-dev")
    fi
    
    # Check for ncurses (try both pkg-config and direct file check)
    if ! pkg-config --exists ncursesw 2>/dev/null; then
        if ! [ -f /usr/include/ncursesw/ncurses.h ] && ! [ -f /usr/include/ncurses.h ]; then
            MISSING+=("libncursesw5-dev")
        fi
    fi
    
    if [ ${#MISSING[@]} -gt 0 ]; then
        echo "Missing dependencies: ${MISSING[*]}"
        echo ""
        echo "Install with:"
        echo "  sudo apt-get install ${MISSING[*]}"
        return 1
    fi
    
    echo "All dependencies found!"
    return 0
}

# Build the project
build() {
    echo "Building project..."
    
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"
    
    cmake .. -DCMAKE_BUILD_TYPE=Release
    
    make -j$(nproc)
    
    echo ""
    echo "Build successful!"
    echo "Executable: $BUILD_DIR/sys-vis"
}

# Run tests (if any)
test() {
    echo "Running tests..."
    
    if [ -d "$BUILD_DIR" ] && [ -f "$BUILD_DIR/test-formatter" ]; then
        echo "=== Running unit tests ==="
        cd "$BUILD_DIR"
        ctest --output-on-failure
        echo ""
    fi
    
    if [ -d "$BUILD_DIR" ] && [ -f "$BUILD_DIR/sys-vis" ]; then
        echo "=== Running integration test ==="
        timeout 2 "$BUILD_DIR/sys-vis" -r 0.5 2>&1 || true
        echo "Test complete!"
    else
        echo "Build first before testing!"
        return 1
    fi
}

# Run the application
run() {
    if [ ! -f "$BUILD_DIR/sys-vis" ]; then
        echo "Project not built. Run ./startup.sh build first."
        return 1
    fi
    
    echo "Starting system monitor..."
    echo "Press 'q' to quit"
    echo ""
    
    "$BUILD_DIR/sys-vis" "$@"
}

# Run as daemon
daemon() {
    if [ ! -f "$BUILD_DIR/sys-vis" ]; then
        echo "Project not built. Run ./startup.sh build first."
        return 1
    fi
    
    echo "Starting system monitor in daemon mode..."
    "$BUILD_DIR/sys-vis" -d "$@"
}

# Clean build
clean() {
    echo "Cleaning build..."
    rm -rf "$BUILD_DIR"
    echo "Clean complete!"
}

# Show usage
usage() {
    echo "Usage: $0 <command>"
    echo ""
    echo "Commands:"
    echo "  build     - Build the project"
    echo "  test      - Run a quick test"
    echo "  run       - Run the application"
    echo "  daemon    - Run as daemon/service"
    echo "  clean     - Clean build artifacts"
    echo ""
    echo "Run options:"
    echo "  ./startup.sh run -r 0.5    # Run with 0.5s refresh"
    echo "  ./startup.sh daemon -r 2   # Daemon with 2s refresh"
}

# Main
case "${1:-help}" in
    build)
        check_deps
        build
        ;;
    test)
        test
        ;;
    run)
        run "${@:2}"
        ;;
    daemon)
        daemon "${@:2}"
        ;;
    clean)
        clean
        ;;
    *)
        usage
        ;;
esac
