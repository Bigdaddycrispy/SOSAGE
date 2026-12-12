#include "core/Log.h"

#include <cstdio>

namespace sosage {

static std::vector<LogEntry>& Store() {
    static std::vector<LogEntry> entries;
    return entries;
}

void Log::Write(LogLevel level, const std::string& text) {
    auto& entries = Store();
    entries.push_back({level, text});
    if (entries.size() > 2000) {
        entries.erase(entries.begin(), entries.begin() + 500);
    }
    const char* tag = level == LogLevel::Info ? "info" : level == LogLevel::Warn ? "warn" : "error";
    std::fprintf(level == LogLevel::Info ? stdout : stderr, "[%s] %s\n", tag, text.c_str());
}

const std::vector<LogEntry>& Log::Entries() {
    return Store();
}

void Log::Clear() {
    Store().clear();
}

}
