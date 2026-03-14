#pragma once

#include <string>

struct SystemInfo {
    std::string hostname;
    std::string os_name;
    std::string kernel_version;
    std::string uptime;
    std::string cpu_model;
};

class SystemInfoGetter {
public:
    SystemInfoGetter();
    
    SystemInfo getInfo();
    
private:
    std::string getUptime();
};
