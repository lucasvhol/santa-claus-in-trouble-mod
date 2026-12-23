#pragma once

#include <cstdint>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

namespace scit::diagnostics {

enum class LogLevel {
    Debug = 0,
    Info = 1,
    Warn = 2,
    Error = 3,
};

class Logger {
public:
    static Logger& Instance();

    void Init(const std::wstring& log_path, LogLevel level, size_t max_bytes = 1048576);
    void SetLevel(LogLevel level);
    LogLevel GetLevel() const;

    void Log(LogLevel level, const char* category, const char* fmt, ...);
    std::vector<std::string> GetRecentLines(size_t max_count = 64) const;
    std::vector<std::string> GetRecentErrors(size_t max_count = 32) const;
    bool ExportDiagnosticReport(const std::wstring& out_path, const std::string& extra_summary) const;
    void Shutdown();
    void LastWords(const char* text);   // at the process's end: never waits for a thread that is gone
    double TakeWriteMs();   // v43: the time spent writing lines since the last call

private:
    Logger() = default;
    ~Logger();

    mutable std::mutex mutex_;
    std::ofstream file_;
    std::wstring log_path_;
    LogLevel level_ = LogLevel::Info;
    size_t max_bytes_ = 1048576;
    size_t written_bytes_ = 0;
    long long write_ticks_ = 0;
    std::vector<std::string> recent_lines_;
    std::vector<std::string> recent_errors_;
};

LogLevel ParseLogLevel(const std::string& s);
const char* LogLevelToString(LogLevel level);

} // namespace scit::diagnostics
