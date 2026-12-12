// sink_factory.cpp — 组装 spdlog sink（UI 面板 / 轮转文件）。这里
// include spdlog（适配层）。
#include "adapters/logging/sink_factory.h"

#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/spdlog.h>

#include <chrono>
#include <mutex>
#include <utility>
#include <vector>

namespace app::adapters{

using namespace app::infra::logging;

namespace{
// "warn" -> Level::warn，未知回退 info
Level levelFromName(const std::string &s)
    {
    if (s == "trace")
        return Level::Trace;
    if (s == "debug")
        return Level::Debug;
    if (s == "info")
        return Level::Info;
    if (s == "warn")
        return Level::Warn;
    if (s == "err" || s == "error")
        return Level::Error;
    if (s == "critical")
        return Level::Critical;
    if (s == "off")
        return Level::Off;
    return Level::Info;
    }

// 把 spdlog 的输出转发给 UI 层回调（不依赖 Qt，桥接在 UI 层做）
class UiSink final : public spdlog::sinks::base_sink<std::mutex>
    {
public:
    explicit UiSink(SinkFactory::UiCallback cb) : cb_(std::move(cb)) {}

protected:
    void sink_it_(const spdlog::details::log_msg &msg) override
        {
        if (!cb_)
            return;
        Record r;
        r.level_ = static_cast<Level>(msg.level);
        r.message_ = std::string_view(msg.payload.data(), msg.payload.size());
        r.file_ = msg.source.filename ? std::string_view(msg.source.filename)
                                     : std::string_view{};
        r.line_ = static_cast<unsigned>(msg.source.line);
        r.time_ = std::chrono::system_clock::now();
        cb_(r); // 同步消费；若需异步请拷贝 Record 再投递
        }
    void flush_() override {}

private:
    SinkFactory::UiCallback cb_;
    };
} // namespace

std::shared_ptr<spdlog::logger> SinkFactory::create(const LogSinkSpec &spec,
                                                    UiCallback ui_cb)
    {
    std::vector<spdlog::sink_ptr> sinks;
    auto levelOf = [&](const std::string &s)
        {
        return static_cast<spdlog::level::level_enum>(levelFromName(s));
        };

    if (spec.file_enabled_)
        {
        auto s = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
            spec.file_path_,
            static_cast<std::size_t>(spec.file_max_size_mb_) * 1024 * 1024,
            static_cast<std::size_t>(spec.file_rotate_count_));
        s->set_level(levelOf(spec.file_level_));
        sinks.push_back(std::move(s));
        }
    if (spec.ui_enabled_ && ui_cb)
        {
        auto s = std::make_shared<UiSink>(std::move(ui_cb));
        s->set_level(levelOf(spec.ui_level_));
        sinks.push_back(std::move(s));
        }

    auto logger =
        std::make_shared<spdlog::logger>("app", sinks.begin(), sinks.end());
    // 总闸放最松，是否输出由各 sink 自己的级别过滤
    logger->set_level(spdlog::level::trace);
    logger->set_pattern(spec.pattern_);
    logger->flush_on(levelOf(spec.flush_level_));
    // 周期刷新：spdlog::flush_every 只对"注册进全局 registry"的 logger 生效，
    // 我们不用 registry 默认 logger，需显式注册（drop
    // 保证重建/关闭周期刷新时幂等）。
    if (const auto existing = spdlog::get("app"); existing)
        {
        spdlog::drop("app");
        }
    if (spec.flush_every_sec_ > 0)
        {
        spdlog::register_logger(logger);
        spdlog::flush_every(std::chrono::seconds(spec.flush_every_sec_));
        }
    else
        {
        spdlog::flush_every(std::chrono::seconds(0)); // 0 = 停止周期刷新
        }
    // 写失败（如 stdout 管道断裂 EPIPE）不致命：忽略，避免 spdlog 默认 error
    // handler 抛异常终止
    logger->set_error_handler([](const std::string &)
        {
        });
    return logger;
    }

} // namespace app::adapters
