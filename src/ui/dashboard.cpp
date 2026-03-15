#include "ui/dashboard.h"
#include "utils/formatter.h"
#include <ncursesw/ncurses.h>
#include <string>
#include <sstream>
#include <vector>
#include <cmath>
#include <unistd.h>
#include <sys/ioctl.h>

Dashboard::Dashboard() : refresh_rate(1.0), height(24) {
    initscr();
    start_color();
    init_pair(1, COLOR_GREEN, COLOR_BLACK);
    init_pair(2, COLOR_YELLOW, COLOR_BLACK);
    init_pair(3, COLOR_RED, COLOR_BLACK);
    init_pair(4, COLOR_CYAN, COLOR_BLACK);
    init_pair(5, COLOR_MAGENTA, COLOR_BLACK);
    noecho();
    curs_set(0);
    timeout(0);
    
    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    width = w.ws_col > 0 ? w.ws_col : 80;
    height = w.ws_row > 0 ? w.ws_row : 24;
}

Dashboard::~Dashboard() {
    endwin();
}

void Dashboard::drawHeader() {
    SystemInfo info = system_info.getInfo();
    
    attron(A_BOLD | COLOR_PAIR(4));
    mvprintw(0, 0, " System Monitor: %s ", info.hostname.c_str());
    attroff(A_BOLD | COLOR_PAIR(4));
    
    std::string os_info = info.os_name + " | " + info.kernel_version;
    mvprintw(0, width - os_info.length() - 2, " %s ", os_info.c_str());
    
    mvprintw(1, 0, " Uptime: %s | CPU: %s ", info.uptime.c_str(), info.cpu_model.substr(0, std::min(40, (int)info.cpu_model.length())).c_str());
    clrtoeol();
    
    for (int i = 2; i < width; i++) {
        mvaddch(2, i, ACS_HLINE);
    }
}

void Dashboard::drawCPU() {
    CPUInfo cpu = cpu_monitor.getInfo();
    
    int row = 3;
    attron(A_BOLD);
    mvprintw(row, 0, " CPU ");
    attroff(A_BOLD);
    clrtoeol();
    
    attron(COLOR_PAIR(1));
    mvprintw(row, 6, "Usage: %s", formatPercent(cpu.usage_percent).c_str());
    attroff(COLOR_PAIR(1));
    
    mvprintw(row, 22, "Cores: %d", cpu.core_count);
    mvprintw(row, 35, "Freq: %s", formatBytes(cpu.frequency * 1000).c_str());
    
    if (cpu.temperature > 0) {
        int color = cpu.temperature > 80 ? 3 : (cpu.temperature > 60 ? 2 : 1);
        attron(COLOR_PAIR(color));
        mvprintw(row, 52, "Temp: %s", formatTemp(cpu.temperature).c_str());
        attroff(COLOR_PAIR(color));
    }
    
    if (cpu.power > 0) {
        mvprintw(row, 65, "Power: %.1fW", cpu.power);
    }
    clrtoeol();
    
    row++;
    for (int i = 0; i < std::min(8, (int)cpu.core_usages.size()); i++) {
        int color = cpu.core_usages[i] > 80 ? 3 : (cpu.core_usages[i] > 50 ? 2 : 1);
        attron(COLOR_PAIR(color));
        mvprintw(row + i/8, 6 + (i % 8) * 8, "C%d:%s", i, formatPercent(cpu.core_usages[i]).substr(0, 4).c_str());
        attroff(COLOR_PAIR(color));
    }
}

void Dashboard::drawGPU() {
    std::vector<GPUInfo> gpus = gpu_monitor.getGPUs();
    
    int row = 5;
    attron(A_BOLD);
    mvprintw(row, 0, " GPU ");
    attroff(A_BOLD);
    clrtoeol();
    
    for (size_t i = 0; i < gpus.size(); i++) {
        GPUInfo& gpu = gpus[i];
        
        std::string type_str;
        switch(gpu.type) {
            case GPUType::NVIDIA: type_str = "NVIDIA"; break;
            case GPUType::AMD: type_str = "AMD"; break;
            case GPUType::Intel: type_str = "Intel"; break;
            case GPUType::Rockchip: type_str = "Rockchip"; break;
            default: type_str = "Unknown";
        }
        
        if (!gpu.available) {
            mvprintw(row, 6, "No GPU detected");
            clrtoeol();
            continue;
        }
        
        std::string name = gpu.name.empty() ? type_str : gpu.name;
        mvprintw(row, 6, "%s", name.c_str());
        
        int col = 25;
        if (gpu.temperature > 0) {
            int color = gpu.temperature > 80 ? 3 : (gpu.temperature > 60 ? 2 : 1);
            attron(COLOR_PAIR(color));
            mvprintw(row, col, "Temp: %s", formatTemp(gpu.temperature).c_str());
            attroff(COLOR_PAIR(color));
            col += 12;
        }
        
        if (gpu.usage_percent > 0) {
            int color = gpu.usage_percent > 80 ? 3 : (gpu.usage_percent > 50 ? 2 : 1);
            attron(COLOR_PAIR(color));
            mvprintw(row, col, "Use: %s", formatPercent(gpu.usage_percent).c_str());
            attroff(COLOR_PAIR(color));
            col += 12;
        }
        
        if (gpu.frequency_mhz > 0) {
            mvprintw(row, col, "Freq: %.0fMHz", gpu.frequency_mhz);
            col += 14;
        }
        
        if (gpu.memory_total_gb > 0) {
            mvprintw(row, col, "Mem: %.1f/%.1fGB", gpu.memory_used_gb, gpu.memory_total_gb);
            col += 20;
        }
        
        if (gpu.power_watts > 0) {
            int color = gpu.power_watts > 200 ? 3 : (gpu.power_watts > 150 ? 2 : 1);
            attron(COLOR_PAIR(color));
            mvprintw(row, col, "Power: %.0fW", gpu.power_watts);
            attroff(COLOR_PAIR(color));
        }
        
        clrtoeol();
        row++;
    }
}

void Dashboard::drawNPU() {
    std::vector<NPUInfo> npus = npu_monitor.getNPU();
    
    int row = 7;
    attron(A_BOLD);
    mvprintw(row, 0, " NPU ");
    attroff(A_BOLD);
    clrtoeol();
    
    for (size_t i = 0; i < npus.size(); i++) {
        NPUInfo& npu = npus[i];
        
        std::string type_str;
        switch(npu.type) {
            case NPUType::IntelMovidius: type_str = "Intel Movidius"; break;
            case NPUType::AMDXDNA: type_str = "AMD XDNA"; break;
            case NPUType::Qualcomm: type_str = "Qualcomm"; break;
            case NPUType::Huawei: type_str = "Huawei"; break;
            case NPUType::Generic: type_str = "NPU"; break;
            default: type_str = "Unknown";
        }
        
        if (!npu.available) {
            mvprintw(row, 6, "No NPU detected");
            clrtoeol();
            continue;
        }
        
        std::string name = npu.name.empty() ? type_str : npu.name;
        mvprintw(row, 6, "%s", name.c_str());
        
        int col = 25;
        if (npu.temperature > 0) {
            int color = npu.temperature > 80 ? 3 : (npu.temperature > 60 ? 2 : 1);
            attron(COLOR_PAIR(color));
            mvprintw(row, col, "Temp: %s", formatTemp(npu.temperature).c_str());
            attroff(COLOR_PAIR(color));
            col += 12;
        }
        
        if (npu.usage_percent > 0) {
            int color = npu.usage_percent > 80 ? 3 : (npu.usage_percent > 50 ? 2 : 1);
            attron(COLOR_PAIR(color));
            mvprintw(row, col, "Use: %s", formatPercent(npu.usage_percent).c_str());
            attroff(COLOR_PAIR(color));
            col += 12;
        }
        
        if (npu.frequency_mhz > 0) {
            mvprintw(row, col, "Freq: %.0fMHz", npu.frequency_mhz);
            col += 14;
        }
        
        if (npu.memory_total_mb > 0) {
            mvprintw(row, col, "Mem: %.0f/%.0fMB", npu.memory_used_mb, npu.memory_total_mb);
        }
        
        clrtoeol();
        row++;
    }
}

void Dashboard::drawMemory() {
    MemoryInfo mem = memory_monitor.getInfo();
    
    int row = 10;
    attron(A_BOLD);
    mvprintw(row, 0, " MEM ");
    attroff(A_BOLD);
    clrtoeol();
    
    mvprintw(row, 6, "RAM: %lu/%lu GB (", mem.used_gb, mem.total_gb);
    int color = mem.usage_percent > 90 ? 3 : (mem.usage_percent > 70 ? 2 : 1);
    attron(COLOR_PAIR(color));
    printw("%s", formatPercent(mem.usage_percent).c_str());
    attroff(COLOR_PAIR(color));
    printw(")");
    clrtoeol();
    
    mvprintw(row + 1, 6, "Swap: %lu/%lu GB (", mem.swap_used_gb, mem.swap_total_gb);
    color = mem.swap_percent > 80 ? 3 : (mem.swap_percent > 50 ? 2 : 1);
    attron(COLOR_PAIR(color));
    printw("%s", formatPercent(mem.swap_percent).c_str());
    attroff(COLOR_PAIR(color));
    printw(")");
    clrtoeol();
}

void Dashboard::drawDisk() {
    std::vector<DiskInfo> disks = disk_monitor.getInfo();
    
    int row = 12;
    attron(A_BOLD);
    mvprintw(row, 0, " DISK ");
    attroff(A_BOLD);
    clrtoeol();
    
    for (size_t i = 0; i < disks.size() && i < 4; i++) {
        DiskInfo& disk = disks[i];
        
        mvprintw(row + i, 6, "%s:", disk.device.c_str());
        
        if (disk.total_gb > 0) {
            int color = disk.usage_percent > 90 ? 3 : (disk.usage_percent > 70 ? 2 : 1);
            attron(COLOR_PAIR(color));
            printw(" %lu/%lu GB (%s)", disk.used_gb, disk.total_gb, formatPercent(disk.usage_percent).c_str());
            attroff(COLOR_PAIR(color));
        }
        
        if (disk.read_bytes_sec > 0 || disk.write_bytes_sec > 0) {
            printw(" R:%s W:%s", formatSpeed(disk.read_bytes_sec).c_str(), formatSpeed(disk.write_bytes_sec).c_str());
        }
        clrtoeol();
    }
}

void Dashboard::drawNetwork() {
    std::vector<NetworkMonitor::NetInterface> interfaces = network_monitor.getInfo();
    
    int row = 15;
    attron(A_BOLD);
    mvprintw(row, 0, " NET ");
    attroff(A_BOLD);
    clrtoeol();
    
    for (size_t i = 0; i < interfaces.size() && i < 4; i++) {
        NetworkMonitor::NetInterface& iface = interfaces[i];
        
        mvprintw(row + i, 6, "%s:", iface.name.c_str());
        
        if (iface.rx_speed > 0 || iface.tx_speed > 0) {
            printw(" \u2193%s \u2191%s", formatSpeed(iface.rx_speed).c_str(), formatSpeed(iface.tx_speed).c_str());
        } else {
            printw(" idle");
        }
        clrtoeol();
    }
}

void Dashboard::render() {
    clear();
    drawHeader();
    drawCPU();
    drawGPU();
    drawNPU();
    drawMemory();
    drawDisk();
    drawNetwork();
    
    mvprintw(height - 1, 0, " Refresh: %.1fs | Press 'q' to quit ", refresh_rate);
    refresh();
}

void Dashboard::setRefreshRate(double rate) {
    refresh_rate = rate;
}
