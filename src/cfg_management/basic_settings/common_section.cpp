#include "cfg_management/basic_settings/common_section.h"

#include "infra/logging/log.h"

namespace app::cfg_management::basic_settings{

using namespace app::infra::config;

void CommonSection::loadFrom(const IConfigStore &store)
    {
    const FieldMap m = store.load(id());
    data_.inbound_address_ =
        fieldOr(m, "inbound_address", data_.inbound_address_);
    data_.inbound_auth_ = fieldOr(m, "inbound_auth", data_.inbound_auth_);
    data_.custom_inbound_ =
        fieldOr(m, "custom_inbound", data_.custom_inbound_);
    data_.inbound_socks_port_ =
        fieldOr(m, "inbound_socks_port", data_.inbound_socks_port_);
    data_.test_latency_url_ =
        fieldOr(m, "test_latency_url", data_.test_latency_url_);
    data_.test_concurrent_ =
        fieldOr(m, "test_concurrent", data_.test_concurrent_);
    data_.test_download_url_ =
        fieldOr(m, "test_download_url", data_.test_download_url_);
    data_.test_download_timeout_ =
        fieldOr(m, "test_download_timeout", data_.test_download_timeout_);
    data_.check_include_pre_ =
        fieldOr(m, "check_include_pre", data_.check_include_pre_);
    data_.old_share_link_format_ =
        fieldOr(m, "old_share_link_format", data_.old_share_link_format_);
    data_.system_proxy_format_ =
        fieldOr(m, "system_proxy_format", data_.system_proxy_format_);
    }

void CommonSection::saveTo(IConfigStore &store) const
    {
    FieldMap m;
    m["inbound_address"] = data_.inbound_address_;
    m["inbound_auth"] = data_.inbound_auth_;
    m["custom_inbound"] = data_.custom_inbound_;
    m["inbound_socks_port"] = data_.inbound_socks_port_;
    m["test_latency_url"] = data_.test_latency_url_;
    m["test_concurrent"] = data_.test_concurrent_;
    m["test_download_url"] = data_.test_download_url_;
    m["test_download_timeout"] = data_.test_download_timeout_;
    m["check_include_pre"] = data_.check_include_pre_;
    m["old_share_link_format"] = data_.old_share_link_format_;
    m["system_proxy_format"] = data_.system_proxy_format_;
    store.save(id(), m);
    }

void CommonSection::apply(const FieldMap &edits, IConfigStore &store)
    {
    //要记得先落盘再更新内存，否则如果落盘失败，内存已经被改了，下一次启动就会用错误的值
    saveTo(store);
    data_.inbound_address_ =
        fieldOr(edits, "inbound_address", data_.inbound_address_);
    data_.inbound_auth_ =
        fieldOr(edits, "inbound_auth", data_.inbound_auth_);
    data_.custom_inbound_ =
        fieldOr(edits, "custom_inbound", data_.custom_inbound_);
    data_.inbound_socks_port_ =
        fieldOr(edits, "inbound_socks_port", data_.inbound_socks_port_);
    data_.test_latency_url_ =
        fieldOr(edits, "test_latency_url", data_.test_latency_url_);
    data_.test_concurrent_ =
        fieldOr(edits, "test_concurrent", data_.test_concurrent_);
    data_.test_download_url_ =
        fieldOr(edits, "test_download_url", data_.test_download_url_);
    data_.test_download_timeout_ =
        fieldOr(edits, "test_download_timeout", data_.test_download_timeout_);
    data_.check_include_pre_ =
        fieldOr(edits, "check_include_pre", data_.check_include_pre_);
    data_.old_share_link_format_ =
        fieldOr(edits, "old_share_link_format", data_.old_share_link_format_);
    data_.system_proxy_format_ =
        fieldOr(edits, "system_proxy_format", data_.system_proxy_format_);
    APP_LOG_INFO("Common settings updated");
    //notifyChange("Common settings updated");
    }

} // namespace app::cfg_management
