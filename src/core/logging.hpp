#ifndef LOGGING_HPP
#define LOGGING_HPP

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <format>
#include <mutex>
#include <optional>
#include <print>
#include <string_view>
#include <utility>

namespace logging {

enum class Level : uint8_t {
    Off = 0,
    Error = 1,
    Warn = 2,
    Info = 3,
    Debug = 4,
};

inline std::atomic<Level> current_level{Level::Info};

inline std::mutex &
output_mutex() noexcept {
    static std::mutex mutex;
    return mutex;
}

inline void
set_level(Level level) noexcept {
    current_level.store(level, std::memory_order_relaxed);
}

inline Level
get_level() noexcept {
    return current_level.load(std::memory_order_relaxed);
}

inline bool
enabled(Level level) noexcept {
    return level != Level::Off && static_cast<uint8_t>(level) <= static_cast<uint8_t>(get_level());
}

inline void
set_quiet(bool quiet) noexcept {
    set_level(quiet ? Level::Off : Level::Info);
}

inline bool
is_quiet() noexcept {
    return get_level() == Level::Off;
}

constexpr std::string_view
level_prefix(Level level) noexcept {
    switch (level) {
    case Level::Error:
        return "[ERROR] ";
    case Level::Warn:
        return "[WARN] ";
    case Level::Info:
        return "[INFO] ";
    case Level::Debug:
        return "[DEBUG] ";
    case Level::Off:
        return "";
    }
    return "";
}

inline std::optional<Level>
parse_level(std::string_view name) noexcept {
    if (name == "off") {
        return Level::Off;
    }
    if (name == "error") {
        return Level::Error;
    }
    if (name == "warn") {
        return Level::Warn;
    }
    if (name == "info") {
        return Level::Info;
    }
    if (name == "debug") {
        return Level::Debug;
    }
    return std::nullopt;
}

template <typename... Args>
inline void
log(Level level, std::format_string<Args...> fmt, Args &&...args) {
    if (!enabled(level)) {
        return;
    }
    std::FILE *stream = (level == Level::Error || level == Level::Warn) ? stderr : stdout;
    std::lock_guard<std::mutex> lock(output_mutex());
    std::print(stream, "{}", level_prefix(level));
    std::println(stream, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
inline void
error(std::format_string<Args...> fmt, Args &&...args) {
    log(Level::Error, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
inline void
warn(std::format_string<Args...> fmt, Args &&...args) {
    log(Level::Warn, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
inline void
info(std::format_string<Args...> fmt, Args &&...args) {
    log(Level::Info, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
inline void
debug(std::format_string<Args...> fmt, Args &&...args) {
    log(Level::Debug, fmt, std::forward<Args>(args)...);
}

class ScopedLevel {
  public:
    explicit ScopedLevel(Level level) noexcept : previous_(get_level()) { set_level(level); }
    ~ScopedLevel() noexcept { set_level(previous_); }

    ScopedLevel(const ScopedLevel &) = delete;
    ScopedLevel &
    operator=(const ScopedLevel &) = delete;

  private:
    Level previous_;
};

class ScopedQuiet {
  public:
    explicit ScopedQuiet(bool quiet = true) noexcept : guard_(quiet ? Level::Off : get_level()) {}

    ScopedQuiet(const ScopedQuiet &) = delete;
    ScopedQuiet &
    operator=(const ScopedQuiet &) = delete;

  private:
    ScopedLevel guard_;
};

} // namespace logging

#endif // LOGGING_HPP
