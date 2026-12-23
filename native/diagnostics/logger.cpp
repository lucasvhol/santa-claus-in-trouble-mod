#include "diagnostics/logger.hpp"

#include <windows.h>

#include <cstdarg>
#include <cstdio>

namespace scit::diagnostics {

LogLevel ParseLogLevel(const std::string& s) {
    if (s == "debug") return LogLevel::Debug;
    if (s == "warn") return LogLevel::Warn;
    if (s == "error") return LogLevel::Error;
    return LogLevel::Info;
}

const char* LogLevelToString(LogLevel level) {
    switch (level) {
    case LogLevel::Debug: return "DEBUG";
    case LogLevel::Info: return "INFO";
    case LogLevel::Warn: return "WARN";
    case LogLevel::Error: return "ERROR";
    }
    return "INFO";
}

Logger& Logger::Instance() {
    static Logger inst;
    return inst;
}

Logger::~Logger() {
    Shutdown();
}

void Logger::Init(const std::wstring& log_path, LogLevel level, size_t max_bytes) {
    std::lock_guard<std::mutex> lock(mutex_);
    level_ = level;
    max_bytes_ = max_bytes > 4096 ? max_bytes : 4096;
    log_path_ = log_path;
    if (file_.is_open()) file_.close();
    // v63: the last five sessions are kept (name.1.log is the one before this, name.5.log the oldest), so that a play
    // can still be read after the game was started again.
    {
        const size_t dot = log_path_.rfind(L'.');
        const std::wstring stem = dot == std::wstring::npos ? log_path_ : log_path_.substr(0, dot), ext = dot == std::wstring::npos ? L"" : log_path_.substr(dot);
        const auto old = [&](int n) { return stem + L".old" + std::to_wstring(n) + ext; };
        DeleteFileW(old(5).c_str());
        for (int n = 4; n >= 1; --n) MoveFileW(old(n).c_str(), old(n + 1).c_str());
        MoveFileW(log_path_.c_str(), old(1).c_str());
    }
    file_.open(log_path_, std::ios::out | std::ios::trunc);
    written_bytes_ = 0;
}

void Logger::SetLevel(LogLevel level) {
    std::lock_guard<std::mutex> lock(mutex_);
    level_ = level;
}

LogLevel Logger::GetLevel() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return level_;
}

void Logger::Log(LogLevel level, const char* category, const char* fmt, ...) {
    if (static_cast<int>(level) < static_cast<int>(level_)) return;

    SYSTEMTIME st{};
    GetLocalTime(&st);

    char msg[1024] = {};
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(msg, sizeof(msg) - 1, fmt, args);
    va_end(args);

    char line[1280] = {};
    std::snprintf(
        line,
        sizeof(line) - 1,
        "[%04u-%02u-%02u %02u:%02u:%02u.%03u] [%s] [%s] %s",
        st.wYear, st.wMonth, st.wDay,
        st.wHour, st.wMinute, st.wSecond, st.wMilliseconds,
        LogLevelToString(level),
        category ? category : "core",
        msg);

    std::lock_guard<std::mutex> lock(mutex_);
    recent_lines_.emplace_back(line);
    if (recent_lines_.size() > 256) {
        recent_lines_.erase(recent_lines_.begin());
    }
    if (level == LogLevel::Error || level == LogLevel::Warn) {
        recent_errors_.emplace_back(line);
        if (recent_errors_.size() > 64) {
            recent_errors_.erase(recent_errors_.begin());
        }
    }

    if (file_.is_open() && written_bytes_ < max_bytes_) {
        LARGE_INTEGER a{}, b{};
        QueryPerformanceCounter(&a);
        file_ << line << '\n';
        file_.flush();
        QueryPerformanceCounter(&b);
        write_ticks_ += b.QuadPart - a.QuadPart;
        written_bytes_ += std::char_traits<char>::length(line) + 1;
    }
}

double Logger::TakeWriteMs() {
    std::lock_guard<std::mutex> lock(mutex_);
    LARGE_INTEGER f{};
    QueryPerformanceFrequency(&f);
    const double ms = f.QuadPart > 0 ? double(write_ticks_) * 1000.0 / double(f.QuadPart) : 0.0;
    write_ticks_ = 0;
    return ms;
}

std::vector<std::string> Logger::GetRecentLines(size_t max_count) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (recent_lines_.size() <= max_count) return recent_lines_;
    return std::vector<std::string>(recent_lines_.end() - static_cast<ptrdiff_t>(max_count), recent_lines_.end());
}

std::vector<std::string> Logger::GetRecentErrors(size_t max_count) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (recent_errors_.size() <= max_count) return recent_errors_;
    return std::vector<std::string>(recent_errors_.end() - static_cast<ptrdiff_t>(max_count), recent_errors_.end());
}

bool Logger::ExportDiagnosticReport(const std::wstring& out_path, const std::string& extra_summary) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::ofstream out(out_path, std::ios::out | std::ios::trunc);
    if (!out.is_open()) return false;
    out << "=== Santa Claus in Trouble: Rewrapped, diagnostic report ===\n";
    out << extra_summary << "\n\n=== Recent Log Lines ===\n";
    for (const auto& l : recent_lines_) {
        out << l << '\n';
    }
    return true;
}

void Logger::LastWords(const char* text) {
    if (!mutex_.try_lock()) return;
    if (file_.is_open()) { file_ << text << '\n'; file_.flush(); }
    mutex_.unlock();
}

void Logger::Shutdown() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_.is_open()) {
        file_.flush();
        file_.close();
    }
}

} // namespace scit::diagnostics
