#include "monitor/gpu_monitor.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstdio>

GPUMonitor::GPUMonitor() : nvidia_available(false), amd_available(false) {
    detectGPUs();
}

GPUMonitor::~GPUMonitor() {}

void GPUMonitor::detectGPUs() {
    gpus.clear();
    
    std::ifstream nvidia_smi("/usr/bin/nvidia-smi");
    if (nvidia_smi.good()) {
        nvidia_available = true;
    }
    
    std::ifstream rocm_smi("/usr/bin/rocm-smi");
    if (rocm_smi.good()) {
        amd_available = true;
    }
    
    std::ifstream amdgpu("/sys/class/drm/card0/device/uevent");
    if (amdgpu.good()) {
        GPUInfo intel_gpu;
        intel_gpu.type = GPUType::Intel;
        intel_gpu.name = "Intel GPU";
        intel_gpu.temperature = 0;
        intel_gpu.usage_percent = 0;
        intel_gpu.memory_used_gb = 0;
        intel_gpu.memory_total_gb = 0;
        intel_gpu.power_watts = 0;
        intel_gpu.available = true;
        gpus.push_back(intel_gpu);
    }
    
    if (nvidia_available) {
        GPUInfo nvidia_gpu;
        nvidia_gpu.type = GPUType::NVIDIA;
        nvidia_gpu.name = "NVIDIA GPU";
        nvidia_gpu.temperature = 0;
        nvidia_gpu.usage_percent = 0;
        nvidia_gpu.memory_used_gb = 0;
        nvidia_gpu.memory_total_gb = 0;
        nvidia_gpu.power_watts = 0;
        nvidia_gpu.available = true;
        gpus.push_back(nvidia_gpu);
    }
    
    if (amd_available) {
        GPUInfo amd_gpu;
        amd_gpu.type = GPUType::AMD;
        amd_gpu.name = "AMD GPU";
        amd_gpu.temperature = 0;
        amd_gpu.usage_percent = 0;
        amd_gpu.memory_used_gb = 0;
        amd_gpu.memory_total_gb = 0;
        amd_gpu.power_watts = 0;
        amd_gpu.available = true;
        gpus.push_back(amd_gpu);
    }
    
    if (gpus.empty()) {
        GPUInfo dummy;
        dummy.type = GPUType::Unknown;
        dummy.name = "No GPU detected";
        dummy.available = false;
        gpus.push_back(dummy);
    }
}

void GPUMonitor::readNVIDIA() {
    if (!nvidia_available) return;
    
    for (auto& gpu : gpus) {
        if (gpu.type != GPUType::NVIDIA) continue;
        
        FILE* pipe = popen("nvidia-smi --query-gpu=name,temperature.gpu,utilization.gpu,memory.used,memory.total,power.draw --format=csv,noheader,nounits 2>/dev/null", "r");
        if (!pipe) continue;
        
        char buffer[256];
        if (fgets(buffer, sizeof(buffer), pipe)) {
            std::istringstream iss(buffer);
            std::string name;
            double temp, util, mem_used, mem_total, power;
            
            std::getline(iss, name, ',');
            iss >> temp;
            iss.ignore(1);
            iss >> util;
            iss.ignore(1);
            iss >> mem_used;
            iss.ignore(1);
            iss >> mem_total;
            iss.ignore(1);
            iss >> power;
            
            gpu.name = name;
            gpu.temperature = temp;
            gpu.usage_percent = util;
            gpu.memory_used_gb = mem_used / 1024.0;
            gpu.memory_total_gb = mem_total / 1024.0;
            gpu.power_watts = power;
        }
        pclose(pipe);
    }
}

void GPUMonitor::readAMD() {
    if (!amd_available) return;
    
    for (auto& gpu : gpus) {
        if (gpu.type != GPUType::AMD) continue;
        
        FILE* pipe = popen("rocm-smi --showtemp --showuse --showmeminfo --showpower 2>/dev/null | head -20", "r");
        if (!pipe) continue;
        
        char buffer[512];
        std::string output;
        while (fgets(buffer, sizeof(buffer), pipe)) {
            output += buffer;
        }
        pclose(pipe);
        
        double temp = 0, util = 0, mem_used = 0, mem_total = 0, power = 0;
        
        std::istringstream iss(output);
        std::string line;
        while (std::getline(iss, line)) {
            if (line.find("Temperature") != std::string::npos) {
                sscanf(line.c_str(), "%*s %*s %*s %lf", &temp);
            } else if (line.find("GPU Use") != std::string::npos) {
                sscanf(line.c_str(), "%*s %*s %*s %lf", &util);
            } else if (line.find("GPU Memory") != std::string::npos) {
                sscanf(line.c_str(), "%*s %*s %*s %lf / %lf", &mem_used, &mem_total);
            } else if (line.find("Average Graphics Package Power") != std::string::npos) {
                sscanf(line.c_str(), "%*s %*s %*s %*s %*s %lf", &power);
            }
        }
        
        gpu.temperature = temp;
        gpu.usage_percent = util;
        gpu.memory_used_gb = mem_used / 1024.0;
        gpu.memory_total_gb = mem_total / 1024.0;
        gpu.power_watts = power;
    }
}

void GPUMonitor::readIntel() {
    for (auto& gpu : gpus) {
        if (gpu.type != GPUType::Intel) continue;
        
        std::ifstream temp_file("/sys/class/drm/card0/device/hwmon/hwmon0/temp1_input");
        if (temp_file.is_open()) {
            double temp;
            temp_file >> temp;
            gpu.temperature = temp / 1000.0;
        }
        
        std::ifstream util_file("/sys/class/drm/card0/device/gpu_busy_percent");
        if (util_file.is_open()) {
            double util;
            util_file >> util;
            gpu.usage_percent = util;
        }
        
        std::ifstream freq_file("/sys/class/drm/card0/device/pp_dpm_sclk");
        if (freq_file.is_open()) {
            std::string line;
            if (std::getline(freq_file, line)) {
                size_t pos = line.find(':');
                if (pos != std::string::npos) {
                    std::string freq_str = line.substr(pos + 1);
                    size_t mhz_pos = freq_str.find("MHz");
                    if (mhz_pos != std::string::npos) {
                        gpu.frequency_mhz = std::stod(freq_str.substr(0, mhz_pos));
                    }
                }
            }
        }
        
        std::ifstream mem_used_file("/sys/class/drm/card0/device/mem_info_vram_used");
        if (mem_used_file.is_open()) {
            uint64_t mem;
            mem_used_file >> mem;
            gpu.memory_used_gb = mem / (1024.0 * 1024.0 * 1024.0);
        }
        
        std::ifstream mem_total_file("/sys/class/drm/card0/device/mem_info_vram_total");
        if (mem_total_file.is_open()) {
            uint64_t mem;
            mem_total_file >> mem;
            gpu.memory_total_gb = mem / (1024.0 * 1024.0 * 1024.0);
        }
    }
}

std::vector<GPUInfo> GPUMonitor::getGPUs() {
    update();
    return gpus;
}

void GPUMonitor::update() {
    readNVIDIA();
    readAMD();
    readIntel();
}
