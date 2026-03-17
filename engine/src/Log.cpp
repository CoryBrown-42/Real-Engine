#include "Log.h"

namespace RealEngine {

    void Log::LogMsg(LogLevel level, const std::string& message, const char* file, int line) {
        if (level < minLevel) return;

        std::lock_guard<std::mutex> lock(mutex);

        LogMessage msg;
        msg.level = level;
        msg.message = message;
        msg.timestamp = GetTimestamp();
        msg.file = file ? file : "";
        msg.line = line;

        messages.push_back(msg);

        // Keep max 1000 messages
        if (messages.size() > 1000) {
            messages.erase(messages.begin());
        }

        // Console output
        const char* levelStr = LevelToString(level);
        std::cout << "[" << msg.timestamp << "] [" << levelStr << "] " << message << std::endl;

        // Fire callback
        if (callback) {
            callback(msg);
        }
    }

    const char* Log::LevelToString(LogLevel level) {
        switch (level) {
            case LogLevel::Trace: return "TRACE";
            case LogLevel::Debug: return "DEBUG";
            case LogLevel::Info:  return "INFO";
            case LogLevel::Warn:  return "WARN";
            case LogLevel::Error: return "ERROR";
            case LogLevel::Fatal: return "FATAL";
            default: return "UNKNOWN";
        }
    }

    std::string Log::GetTimestamp() {
        time_t now = time(0);
        struct tm timeinfo;
#ifdef _WIN32
        localtime_s(&timeinfo, &now);
#else
        localtime_r(&now, &timeinfo);
#endif
        char buf[64];
        strftime(buf, sizeof(buf), "%H:%M:%S", &timeinfo);
        return std::string(buf);
    }
}
