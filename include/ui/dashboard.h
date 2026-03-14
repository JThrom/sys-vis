#pragma once

#include "monitor/cpu_monitor.h"
#include "monitor/gpu_monitor.h"
#include "monitor/npu_monitor.h"
#include "monitor/memory_monitor.h"
#include "monitor/disk_network_monitor.h"
#include "monitor/system_info.h"

class Dashboard {
public:
    Dashboard();
    ~Dashboard();
    
    void render();
    void setRefreshRate(double rate);
    
private:
    void drawHeader();
    void drawCPU();
    void drawGPU();
    void drawNPU();
    void drawMemory();
    void drawDisk();
    void drawNetwork();
    
    CPUMonitor cpu_monitor;
    GPUMonitor gpu_monitor;
    NPUMonitor npu_monitor;
    MemoryMonitor memory_monitor;
    DiskMonitor disk_monitor;
    NetworkMonitor network_monitor;
    SystemInfoGetter system_info;
    
    double refresh_rate;
    int width;
    int height;
};
