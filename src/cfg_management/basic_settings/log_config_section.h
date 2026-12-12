// log_config_section.h — 日志自身也是一个配置段（sink 勾选、各 sink
// 级别、轮转参数）。文件: Config/log.json。由 UI
// 的日志设置对话框编辑，写回后触发日志重建。
#pragma once

#include "infra/config/i_config_section.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace app::cfg_management{

struct LogSettings
    {
    bool ui_enabled_ = true;
    std::string ui_level_ = "info";

    bool file_enabled_ = true;
    std::string file_level_ = "debug";
    std::string file_path_ = "logs/app.log";
    std::int64_t file_max_size_mb_ = 5;
    std::int64_t file_rotate_count_ = 3;
    // flush 策略：达到该级别即落盘（off = 不主动刷新）；flush_every_sec > 0
    // 时每 N 秒周期刷新
    std::string flush_level_ = "info";
    std::int64_t flush_every_sec_ = 0;
    };

class LogConfigSection final : public app::infra::config::IConfigSection
    {
public:
    std::string_view id() const noexcept override { return "basic/log"; }

    void loadFrom(const app::infra::config::IConfigStore &store) override;
    void saveTo(app::infra::config::IConfigStore &store) const override;

    void apply(const app::infra::config::FieldMap &edits,
               app::infra::config::IConfigStore &store) override;

    LogSettings &data() noexcept { return data_; }
    const LogSettings &data() const noexcept { return data_; }

    // 把一份强类型设置转成字段表（键名与 saveTo 写出的完全一致）。
    // 独立出来的唯一用途：保存成功但"按新配置重建日志"失败时，调用方要回滚到
    // 上一份可用设置，需要重建旧字段表 —— 不能让 UI 层自己抄一份键名。
    static app::infra::config::FieldMap toFields(const LogSettings &settings);

   // 回滚专用：把内存与磁盘一起退回给定设置，并且不发 notifyChange。
   // 为什么不用 apply()：apply
   // 的语义是"用户改了设置"，会触发订阅者弹"设置已更新"；
   // 回滚恰恰表示"这次改动没生效"，再弹一次成功提示会误导用户。
    void restore(
        const LogSettings &settings, app::infra::config::IConfigStore &store);

private:
    LogSettings data_;
    };

} // namespace app::cfg_management
