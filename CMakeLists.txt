cmake_minimum_required(VERSION 3.16)
project(sys-vis VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find ncursesw via pkg-config
find_package(PkgConfig)
if(PkgConfig_FOUND)
    pkg_check_modules(NCURSESW REQUIRED ncursesw)
endif()

# Find libsensors
set(SENSORS_INCLUDE_DIRS "/usr/include")
set(SENSORS_LIBRARY "/usr/lib/aarch64-linux-gnu/libsensors.so")

if(NOT EXISTS ${SENSORS_LIBRARY})
    set(SENSORS_LIBRARY "/usr/lib/libsensors.so")
endif()

if(NOT EXISTS ${SENSORS_LIBRARY})
    message(FATAL_ERROR "libsensors not found. Install libsensors-dev or lm-sensors.")
endif()

message(STATUS "Found libsensors: include=${SENSORS_INCLUDE_DIRS}, lib=${SENSORS_LIBRARY}")

set(SOURCES
    src/main.cpp
    src/monitor/cpu_monitor.cpp
    src/monitor/gpu_monitor.cpp
    src/monitor/npu_monitor.cpp
    src/monitor/memory_monitor.cpp
    src/monitor/disk_network_monitor.cpp
    src/monitor/system_info.cpp
    src/ui/dashboard.cpp
    src/utils/formatter.cpp
)

add_executable(sys-vis ${SOURCES})

target_include_directories(sys-vis PRIVATE
    ${SENSORS_INCLUDE_DIRS}
    ${NCURSESW_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/include
)

target_link_directories(sys-vis PRIVATE
    ${SENSORS_LIBRARY_DIRS}
    ${NCURSESW_LIBRARY_DIRS}
)

target_link_libraries(sys-vis
    ${SENSORS_LIBRARY}
    ${NCURSESW_LIBRARIES}
    pthread
    dl
)

install(TARGETS sys-vis DESTINATION bin)

# Tests
enable_testing()

set(TEST_SOURCES
    tests/formatter_test.cpp
    tests/catch_amalgamated.cpp
    src/utils/formatter.cpp
    src/monitor/system_info.cpp
)

add_executable(test-formatter ${TEST_SOURCES})

target_include_directories(test-formatter PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/tests
)

target_link_libraries(test-formatter pthread dl)

add_test(NAME formatter_test COMMAND test-formatter)
