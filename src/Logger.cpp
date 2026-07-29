#include "Logger.h"
#include <chrono>
#include <iomanip>
#include <sstream>

namespace NanoExchange {

Logger::~Logger() {
    if (logFile_.is_open()) {
        logFile_.close();
    }
}

bool Logger::enableFile(const std::string& filepath) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (logFile_.is_open()) {
        logFile_.close();
    }
    logFile_.open(filepath, std::ios::out | std::ios::app);
    logToFile_ = logFile_.is_open();
    return logToFile_;
}

void Logger::disableFile() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (logFile_.is_open()) {
        logFile_.close();
    }
    logToFile_ = false;
}

static std::string levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO ";
        case LogLevel::WARN:  return "WARN ";
        case LogLevel::ERROR: return "ERROR";
        case LogLevel::OFF:   return "OFF  ";
    }
    return "UNKNOWN";
}

void Logger::log(LogLevel level, const std::string& message) {
    if (level < currentLevel_ || level == LogLevel::OFF) {
        return;
    }

    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

    std::ostringstream ss;
    ss << std::put_time(std::localtime(&timeT), "%Y-%m-%d %H:%M:%S")
       << '.' << std::setfill('0') << std::setw(3) << ms.count()
       << " [" << levelToString(level) << "] " << message << "\n";

    std::string formattedMsg = ss.str();

    std::lock_guard<std::mutex> lock(mutex_);
    if (logToConsole_) {
        std::cout << formattedMsg << std::flush;
    }
    if (logToFile_ && logFile_.is_open()) {
        logFile_ << formattedMsg << std::flush;
    }
}

} // namespace NanoExchange
