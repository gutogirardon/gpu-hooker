#pragma once

#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <ctime>

namespace gpu_hooker {

inline std::string getTimestampFilename(const std::string& prefix = "foto_",
                                        const std::string& suffix = ".png") {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    std::tm tm;
    localtime_s(&tm, &time);
    std::ostringstream oss;
    oss << prefix
        << std::put_time(&tm, "%Y-%m-%d_%H-%M-%S")
        << "_" << std::setfill('0') << std::setw(3) << ms.count()
        << suffix;
    return oss.str();
}

}
