// app_context.h — 应用装配上下文：把 store / 配置段 / 控制器 / 日志桥接注入 UI。
// 只存指针与前向声明，避免在上下文头文件中引入 Qt 头文件。
#pragma once

//#include "infra/config/i_config_section.h"
#include "infra/config/i_config_store.h"

#include <functional>

namespace app::business::node_management::infrastructure { class SubscriptionRepository; }
namespace app::adapters::qt { class QtLogBridge; }
namespace app::cfg_management { class AppSettingsSection; }
namespace app::cfg_management { class LogConfigSection; }
namespace app::cfg_management::basic_settings { class CommonSection; }
namespace app::business::node_management::application { class NodeController; }


namespace app::assembly {

struct AppContext
    {
    app::infra::config::IConfigStore *store_ = nullptr;

    app::cfg_management::LogConfigSection* log_ = nullptr;
    app::cfg_management::basic_settings::CommonSection* common_ = nullptr;
    app::business::node_management::infrastructure::SubscriptionRepository* subscription_repo_ = nullptr;
    app::business::node_management::application::NodeController* node_controller_ = nullptr;

    app::adapters::qt::QtLogBridge* log_bridge_ = nullptr;

    // 应用日志配置：读 LogConfigSection -> SinkFactory -> Log::reconfigure
    std::function<void()> reload_logging_;
    };

} // namespace app::assembly
