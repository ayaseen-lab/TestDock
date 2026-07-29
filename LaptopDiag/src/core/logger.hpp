#pragma once

#include <string>
#include <fstream>
#include <mutex>
#include <memory>

namespace laptopdiag {

enum class LogLevel {
    Debug,
    Info,
    Warning,
    Error
};

/**
 * @brief Thread-safe file and console logger with PII masking.
 */
class Logger {
public:
    static Logger& Instance();

    void Initialize(const std::string& logPath);
    void Log(LogLevel level, const std::string& message);
    void Debug(const std::string& message) { Log(LogLevel::Debug, message); }
    void Info(const std::string& message) { Log(LogLevel::Info, message); }
    void Warning(const std::string& message) { Log(LogLevel::Warning, message); }
    void Error(const std::string& message) { Log(LogLevel::Error, message); }

private:
    Logger() = default;
    std::string MaskPII(const std::string& message) const;
    std::string LevelToString(LogLevel level) const;

    std::mutex mutex_;
    std::ofstream file_;
    bool initialized_ = false;
};

#define LOG_DEBUG(msg) laptopdiag::Logger::Instance().Debug(msg)
#define LOG_INFO(msg)  laptopdiag::Logger::Instance().Info(msg)
#define LOG_WARN(msg)  laptopdiag::Logger::Instance().Warning(msg)
#define LOG_ERROR(msg) laptopdiag::Logger::Instance().Error(msg)

} // namespace laptopdiag
