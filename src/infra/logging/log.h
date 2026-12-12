// log.h — 日志抽象 + 门面（业务逻辑唯一需要 include 的日志头）。
//
// 设计要点（与 UML 包图架构一致，C++20）：
//  * 业务只见 ILogger / ISink / Log 门面，绝不 include <spdlog>。
//  * Log 门面是"静态全局访问点"，但不是全局可变对象：持有
//  std::shared_ptr<ILogger>，
//    实现由 Bootstrapper 注入，测试可注入 fake。任何模块任何位置都能写日志。
//  * 配置加载后由 Bootstrapper 注入 logger；此前日志不输出。
//  * 类型安全格式化使用 C++20 std::format（编译期校验格式串）；调用点用
//  std::source_location。
#pragma once

#include <chrono>
#include <format>
#include <memory>
#include <source_location>
#include <string_view>
#include <utility>

namespace app::infra::logging
    {

enum class Level : int
    {
    Trace = 0,
    Debug,
    Info,
    Warn,
    Error,
    Critical,
    Off
    };

inline std::string_view levelName(Level l) noexcept
    {
    switch (l)
        {
    case Level::Trace:
        return "trace";
    case Level::Debug:
        return "debug";
    case Level::Info:
        return "info";
    case Level::Warn:
        return "warn";
    case Level::Error:
        return "error";
    case Level::Critical:
        return "critical";
    case Level::Off:
        return "off";
        }
    return "?";
    }

// 一条日志记录（sink 收到的）
struct Record
    {
    Level level_;
    std::string_view message_;
    std::string_view file_;
    unsigned line_;
    std::chrono::system_clock::time_point time_;
    };

// 输出目标抽象（适配器目标）：轮转文件 / UI（Qt）
class ISink
    {
public:
    virtual ~ISink() = default;
    virtual void write(const Record &rec) = 0;
    virtual Level minLevel() const noexcept = 0;
    };

// 日志后端抽象（适配器目标）：spdlog 只是其中一种实现
class ILogger
    {
public:
    virtual ~ILogger() = default;
    virtual void
    log(Level level, std::string_view msg,
        const std::source_location &loc = std::source_location::current()) = 0;
    virtual bool enabled(Level level) const noexcept = 0;
    virtual void flush() = 0;
    };

// 门面：静态全局访问点（非全局可变对象）
class Log
    {
public:
    // 配置就绪后，注入按配置构建的 logger
    static void reconfigure(std::shared_ptr<ILogger> logger);
    static void shutdown();

    static ILogger &get();

    // 非模板：接收已格式化字符串（零格式化依赖），不传 source_location 时，默认参数会记录调用它的位置
    static void
    debug(std::string_view msg,
          const std::source_location &loc = std::source_location::current());
    static void
    info(std::string_view msg,
         const std::source_location &loc = std::source_location::current());
    static void
    warn(std::string_view msg,
         const std::source_location &loc = std::source_location::current());
    static void
    error(std::string_view msg,
          const std::source_location &loc = std::source_location::current());
    static void
    critical(std::string_view msg,
             const std::source_location &loc = std::source_location::current());

    // 显式携带调用点（配合下方宏使用，能拿到业务真实调用行；
    // 便捷 info(fmt, args...) 的调用点会落在 log.h，因为 current()
    // 在模板内求值）。
    template <typename... Args>
    static void at(Level lv, const std::source_location &loc,
                   std::format_string<Args...> fmt, Args &&...args)
        {
        get().log(lv, std::format(fmt, std::forward<Args>(args)...), loc);
        }

private:
    static std::shared_ptr<ILogger> &impl();
    };

} // namespace app::infra::logging

// 调用点正确的便捷宏（与 spdlog 做法一致）：宏展开处
// std::source_location::current() 即业务调用行
#define APP_LOG_DEBUG(...)                                                     \
    ::app::infra::logging::Log::at(::app::infra::logging::Level::Debug,        \
                                   ::std::source_location::current(),          \
                                   __VA_ARGS__)
#define APP_LOG_INFO(...)                                                      \
    ::app::infra::logging::Log::at(::app::infra::logging::Level::Info,         \
                                   ::std::source_location::current(),          \
                                   __VA_ARGS__)
#define APP_LOG_WARN(...)                                                      \
    ::app::infra::logging::Log::at(::app::infra::logging::Level::Warn,         \
                                   ::std::source_location::current(),          \
                                   __VA_ARGS__)
#define APP_LOG_ERROR(...)                                                     \
    ::app::infra::logging::Log::at(::app::infra::logging::Level::Error,        \
                                   ::std::source_location::current(),          \
                                   __VA_ARGS__)
#define APP_LOG_CRITICAL(...)                                                  \
    ::app::infra::logging::Log::at(::app::infra::logging::Level::Critical,     \
                                   ::std::source_location::current(),          \
                                   __VA_ARGS__)
