// common_section.h — CommonSection 选项卡基础设置段。文件：assets/config/basic/common.json
#pragma once

#include "infra/config/i_config_section.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace app::cfg_management::basic_settings{

struct CommonSettings
    {
    std::string inbound_address_ = "127.0.0.1";
    std::string inbound_auth_ = "{}";
    std::string custom_inbound_ = "{\"inbounds\": []}";
    std::int64_t inbound_socks_port_ = 2080;
    std::string test_latency_url_ = "http://cp.cloudflare.com/";
    std::int64_t test_concurrent_ = 5;
    std::string test_download_url_ =
        "http://cachefly.cachefly.net/10mb.test";
    std::int64_t test_download_timeout_ = 30;
    bool check_include_pre_ = false;
    bool old_share_link_format_ = false;
    std::string system_proxy_format_ = "env";
    };

class CommonSection final : public app::infra::config::IConfigSection
    {
public:
    std::string_view id() const noexcept override { return "basic/common"; }

    void loadFrom(const app::infra::config::IConfigStore &store) override;
    void saveTo(app::infra::config::IConfigStore &store) const override;

    void apply(const app::infra::config::FieldMap &edits,
               app::infra::config::IConfigStore &store) override;

    CommonSettings &data() noexcept { return data_; }
    const CommonSettings &data() const noexcept { return data_; }

private:
    CommonSettings data_;
    };

} // namespace app::cfg_management
