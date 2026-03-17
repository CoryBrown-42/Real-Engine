#pragma once

#include <string>
#include <sstream>
#include <vector>
#include <functional>
#include <mutex>
#include <ctime>
#include <iostream>

namespace RealEngine {

    enum class LogLevel {
        Trace = 0,
        Debug,
        Info,
        Warn,
        Error,
        Fatal
    };

    struct LogMessage {
        LogLevel level;
        std::string message;
        std::string timestamp;
        std::string file;
        int line;
    };

    class Log {
    public:
        static Log& GetInstance() {
            static Log instance;
            return instance;
        }

        void SetLevel(LogLevel level) { minLevel = level; }
        LogLevel GetLevel() const { return minLevel; }

        void LogMsg(LogLevel level, const std::string& message, const char* file = "", int line = 0);

        // Get recent messages (for console panel)
        const std::vector<LogMessage>& GetMessages() const { return messages; }
        void Clear() { std::lock_guard<std::mutex> lock(mutex); messages.clear(); }

        // Callback for real-time log updates
        using LogCallback = std::function<void(const LogMessage&)>;
        void SetCallback(LogCallback cb) { callback = cb; }

    private:
        Log() : minLevel(LogLevel::Trace) {}
        ~Log() = default;

        static const char* LevelToString(LogLevel level);
        static std::string GetTimestamp();

        LogLevel minLevel;
        std::vector<LogMessage> messages;
        mutable std::mutex mutex;
        LogCallback callback;
    };
}

// Convenience macros
#define RE_LOG_TRACE(msg)   RealEngine::Log::GetInstance().LogMsg(RealEngine::LogLevel::Trace, msg, __FILE__, __LINE__)
#define RE_LOG_DEBUG(msg)   RealEngine::Log::GetInstance().LogMsg(RealEngine::LogLevel::Debug, msg, __FILE__, __LINE__)
#define RE_LOG_INFO(msg)    RealEngine::Log::GetInstance().LogMsg(RealEngine::LogLevel::Info,  msg, __FILE__, __LINE__)
#define RE_LOG_WARN(msg)    RealEngine::Log::GetInstance().LogMsg(RealEngine::LogLevel::Warn,  msg, __FILE__, __LINE__)
#define RE_LOG_ERROR(msg)   RealEngine::Log::GetInstance().LogMsg(RealEngine::LogLevel::Error, msg, __FILE__, __LINE__)
#define RE_LOG_FATAL(msg)   RealEngine::Log::GetInstance().LogMsg(RealEngine::LogLevel::Fatal, msg, __FILE__, __LINE__)
