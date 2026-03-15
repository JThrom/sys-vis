#define CATCH_CONFIG_MAIN
#include "catch_amalgamated.hpp"
#include "utils/formatter.h"
#include "monitor/system_info.h"
#include <cstdint>

TEST_CASE("formatBytes", "[formatter]") {
    CHECK(formatBytes(0) == "0 B");
    CHECK(formatBytes(512) == "512 B");
    CHECK(formatBytes(1024) == "1.0 KB");
    CHECK(formatBytes(1536) == "1.5 KB");
    CHECK(formatBytes(1048576) == "1.0 MB");
    CHECK(formatBytes(1572864) == "1.5 MB");
    CHECK(formatBytes(1073741824) == "1.0 GB");
    CHECK(formatBytes(1610612736) == "1.5 GB");
}

TEST_CASE("formatSpeed", "[formatter]") {
    CHECK(formatSpeed(0) == "0 B/s");
    CHECK(formatSpeed(1024) == "1.0 KB/s");
    CHECK(formatSpeed(1048576) == "1.0 MB/s");
}

TEST_CASE("formatPercent", "[formatter]") {
    CHECK(formatPercent(0.0) == "0.0%");
    CHECK(formatPercent(50.0) == "50.0%");
    CHECK(formatPercent(100.0) == "100.0%");
    CHECK(formatPercent(99.9) == "99.9%");
}

TEST_CASE("formatTemp", "[formatter]") {
    CHECK(formatTemp(0) == "0°C");
    CHECK(formatTemp(50) == "50°C");
    CHECK(formatTemp(85) == "85°C");
    CHECK(formatTemp(99.9) == "100°C");
}

TEST_CASE("getUptimeString", "[system_info]") {
    CHECK(getUptimeString(0) == "0m");
    CHECK(getUptimeString(60) == "1m");
    CHECK(getUptimeString(120) == "2m");
    CHECK(getUptimeString(3661) == "1h 1m");
    CHECK(getUptimeString(86400) == "1d 0h 0m");
    CHECK(getUptimeString(90061) == "1d 1h 1m");
}
