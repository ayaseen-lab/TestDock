#include "core/logger.hpp"
#include "utils/string_utils.hpp"
#include "core/environment.hpp"

#include <iostream>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <regex>

namespace laptopdiag {

Logger& Logger::Instance() {
    static Logger instance;
    return instance;
}

void Logger::Initialize(const std::string& logPath) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (initialized_) return;
    file_.open(logPath, std::ios::app);
    initialized_ = file_.is_open();
}

void Logger::Log(LogLevel level, const std::string& message) {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
    localtime_s(&tm, &time);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S") << " [" << LevelToString(level) << "] "
        << MaskPII(message);

    std::string line = oss.str();
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (initialized_) file_ << line << std::endl;
    }

    if (Environment::Detect() != RuntimeMode::WinPE || level >= LogLevel::Warning) {
        std::cout << line << std::endl;
    }
}

std::string Logger::MaskPII(const std::string& message) const {
    static const std::regex emailRegex(R"(([a-zA-Z0-9._%+-]+)@([a-zA-Z0-9.-]+\.[a-zA-Z]{2,}))");
    return std::regex_replace(message, emailRegex, "$1***@$2");
}

std::string Logger::LevelToString(LogLevel level) const {
    switch (level) {
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info: return "INFO";
        case LogLevel::Warning: return "WARN";
        case LogLevel::Error: return "ERROR";
        default: return "UNKNOWN";
    }
}

} // namespace laptopdiag
