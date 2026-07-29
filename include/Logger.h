#ifndef NANOEXCHANGE_LOGGER_H
#define NANOEXCHANGE_LOGGER_H

#include <string>
#include <fstream>
#include <iostream>
#include <mutex>
#include <memory>

namespace NanoExchange {

enum class LogLevel : uint8_t {
    DEBUG,
    INFO,
    WARN,
    ERROR,
    OFF
};

class Logger {
private:
    LogLevel currentLevel_{LogLevel::INFO};
    std::ofstream logFile_;
    bool logToConsole_{true};
    bool logToFile_{false};
    mutable std::mutex mutex_;

    Logger() = default;

public:
    ~Logger();

    static Logger& getInstance() {
        static Logger instance;
        return instance;
    }

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    void setLogLevel(LogLevel level) noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        currentLevel_ = level;
    }

    LogLevel getLogLevel() const noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        return currentLevel_;
    }

    void enableConsole(bool enable) noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        logToConsole_ = enable;
    }

    bool enableFile(const std::string& filepath);
    void disableFile();

    void log(LogLevel level, const std::string& message);
    void debug(const std::string& message) { log(LogLevel::DEBUG, message); }
    void info(const std::string& message)  { log(LogLevel::INFO, message); }
    void warn(const std::string& message)  { log(LogLevel::WARN, message); }
    void error(const std::string& message) { log(LogLevel::ERROR, message); }
};

#define LOG_DEBUG(msg) NanoExchange::Logger::getInstance().debug(msg)
#define LOG_INFO(msg)  NanoExchange::Logger::getInstance().info(msg)
#define LOG_WARN(msg)  NanoExchange::Logger::getInstance().warn(msg)
#define LOG_ERROR(msg) NanoExchange::Logger::getInstance().error(msg)

} // namespace NanoExchange

#endif // NANOEXCHANGE_LOGGER_H
