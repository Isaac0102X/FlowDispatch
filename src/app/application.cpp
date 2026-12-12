
#include "application.h"

#include "adapters/json/json_config_store.h"
#include "adapters/logging/sink_factory.h"
#include "adapters/qt/qt_log_bridge.h"
#include "adapters/spdlog/spdlog_logger.h"
#include "business/node_management/infrastructure/subscription_repository.h"
#include "business/node_management/application/node_controller.h"
#include "app_context.h"
#include "cfg_management/config_registry.h"
#include "cfg_management/basic_settings/log_config_section.h"
#include "cfg_management/basic_settings/common_section.h"
#include "infra/logging/log.h"
#include "../ui/main_window.h"

#include <QApplication>
#include <QTimer>

#include <filesystem>
#include <memory>
#include <cassert>

namespace app::assembly{

using namespace app::infra::logging;
using namespace app::cfg_management;

namespace{

std::filesystem::path resolveConfigDir()
    {
    if (const char *env = std::getenv("APP_CONFIG_DIR");
        env != nullptr && *env != '\0')
        {
        return std::filesystem::path(env);
        }
    return std::filesystem::path(
               QCoreApplication::applicationDirPath().toStdString()) /
           "Config";
    }

// 配置里的相对路径（如日志 "logs/app.log"）统一解析到 exe 目录，
// 保证绿色版的日志、配置文件都跟着程序走，而不是跟着当前工作目录跑。
// 返回空 path 表示失败，调用方决定怎么处理
std::filesystem::path resolveRuntimePath(const std::string& configured)
    {
    if (configured.empty())
        return {};

    std::filesystem::path p(configured);
    if (!p.is_absolute())
        p = std::filesystem::path(
                QCoreApplication::applicationDirPath().toStdString()) / p;

    std::error_code ec;
    auto r = std::filesystem::weakly_canonical(p, ec);
    return ec ? std::filesystem::path{} : r;
    }

void configureLogging(
    const LogConfigSection &log, ::app::adapters::qt::QtLogBridge &bridge)
    {
    ::app::adapters::LogSinkSpec spec;
    spec.ui_enabled_ = log.data().ui_enabled_;
    spec.ui_level_ = log.data().ui_level_;
    spec.file_enabled_ = log.data().file_enabled_;
    spec.file_level_ = log.data().file_level_;
    // 日志相对路径统一相对 exe 目录（绿色版所有落盘产物都跟着程序走）
    spec.file_path_ = resolveRuntimePath(log.data().file_path_);
    spec.file_max_size_mb_ = log.data().file_max_size_mb_;
    spec.file_rotate_count_ = log.data().file_rotate_count_;
    spec.flush_level_ = log.data().flush_level_;
    spec.flush_every_sec_ = log.data().flush_every_sec_;

    std::error_code ec;
    std::filesystem::create_directories(
        std::filesystem::path(spec.file_path_).parent_path(), ec);

    Log::reconfigure(std::make_shared<::app::adapters::SpdlogLogger>(
        ::app::adapters::SinkFactory::create(spec, bridge.callback())));
    }

} // namespace

int runApplication()
    {
    // 配置存储：<exe目录>/Config；模板(*.default.json)与用户配置(*.json)分离
    // ---- 布局与升级语义见 adapters/json/json_config_store.h 顶部说明。
    const auto config_dir = resolveConfigDir();
    auto store = std::make_shared<::app::adapters::JsonConfigStore>(config_dir);

    app::cfg_management::basic_settings::CommonSection common;
    LogConfigSection log;

    ConfigRegistry registry;
    registry.registerSection(log);
    registry.registerSection(common);
    registry.loadAll(*store);
    registry.saveMissing(*store);

    ::app::business::node_management::infrastructure::SubscriptionRepository subscription_repo(*store);
    subscription_repo.reload();

    // ---- 日志桥接（Qt 信号槽把任意线程的日志投递到 UI 线程）----
    app::adapters::qt::QtLogBridge log_bridge;
    // ---- 配置完成后按日志配置创建 UI / 文件 sink ----
    auto reload_logging = [&log, &log_bridge]
        {
        configureLogging(log, log_bridge);
        };
    reload_logging();

    // ---- 业务 Facade：注入 MainWindow ----
    app::business::node_management::application::NodeController node_controller(subscription_repo);

    // ---- 装配上下文并显示主窗口 ----
    AppContext ctx;

    ctx.store_ = store.get();
    ctx.log_ = &log;
    ctx.common_ = &common;
    ctx.subscription_repo_ = &subscription_repo;
    ctx.node_controller_ = &node_controller;
    ctx.log_bridge_ = &log_bridge;
    ctx.reload_logging_ = reload_logging;

    app::ui::MainWindow window(ctx);
    APP_LOG_INFO("Config Dir is： {}", config_dir.string());

    window.show();

    const int rc = QApplication::exec();

    Log::shutdown();
    return rc;
    }

} // namespace app::assembly
