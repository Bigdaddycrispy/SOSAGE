#pragma once

#include <string>
#include <vector>

namespace sosage {

enum class LogLevel { Info, Warn, Error };

struct LogEntry {
    LogLevel level;
    std::string text;
};

class Log {
public:
    static void Write(LogLevel level, const std::string& text);
    static void Info(const std::string& text) { Write(LogLevel::Info, text); }
    static void Warn(const std::string& text) { Write(LogLevel::Warn, text); }
    static void Error(const std::string& text) { Write(LogLevel::Error, text); }
    static const std::vector<LogEntry>& Entries();
    static void Clear();
};

}
