#include "log_config_section.h"

#include "infra/logging/log.h"

namespace app::cfg_management{

using namespace app::infra::config;

void LogConfigSection::loadFrom(const IConfigStore &store)
    {
    const FieldMap m = store.load(id());
    data_.ui_enabled_ = fieldOr(m, "ui_enabled", data_.ui_enabled_);
    data_.ui_level_ = fieldOr(m, "ui_level", data_.ui_level_);
    data_.file_enabled_ = fieldOr(m, "file_enabled", data_.file_enabled_);
    data_.file_level_ = fieldOr(m, "file_level", data_.file_level_);
    data_.file_path_ = fieldOr(m, "file_path", data_.file_path_);
    data_.file_max_size_mb_ =
        fieldOr(m, "file_max_size_mb", data_.file_max_size_mb_);
    data_.file_rotate_count_ =
        fieldOr(m, "file_rotate_count", data_.file_rotate_count_);
    data_.flush_level_ = fieldOr(m, "flush_level", data_.flush_level_);
    data_.flush_every_sec_ =
        fieldOr(m, "flush_every_sec", data_.flush_every_sec_);
    }

FieldMap LogConfigSection::toFields(const LogSettings &settings)
    {
    // 键名只在这里出现一次：saveTo 与回滚都复用它，避免两处键表漂移后
    // "回滚写出的配置文件缺键 / 多键"，反而制造出下一次启动的坏配置。
    FieldMap m;
    m["ui_enabled"] = settings.ui_enabled_;
    m["ui_level"] = settings.ui_level_;
    m["file_enabled"] = settings.file_enabled_;
    m["file_level"] = settings.file_level_;
    m["file_path"] = settings.file_path_;
    m["file_max_size_mb"] = settings.file_max_size_mb_;
    m["file_rotate_count"] = settings.file_rotate_count_;
    m["flush_level"] = settings.flush_level_;
    m["flush_every_sec"] = settings.flush_every_sec_;
    return m;
    }

void LogConfigSection::saveTo(IConfigStore &store) const
    {
    store.save(id(), toFields(data_));
    }

void LogConfigSection::restore(const LogSettings &settings, IConfigStore &store)
    {
    // 先落盘、后改内存（与 TaskRepository
    // 的写入顺序一致）：写盘失败时内存不动，
    // 仍与磁盘保持一致，不会出现"内存里是旧值、磁盘上是新值"的分裂状态。
    store.save(id(), toFields(settings));
    data_ = settings;
    }

void LogConfigSection::apply(const FieldMap &edits, IConfigStore &store)
    {
    //要记得先落盘再更新内存，否则如果落盘失败，内存已经被改了，下一次启动就会用错误的值
    saveTo(store);
    data_.ui_enabled_ = fieldOr(edits, "ui_enabled", data_.ui_enabled_);
    data_.ui_level_ = fieldOr(edits, "ui_level", data_.ui_level_);
    data_.file_enabled_ = fieldOr(edits, "file_enabled", data_.file_enabled_);
    data_.file_level_ = fieldOr(edits, "file_level", data_.file_level_);
    data_.file_path_ = fieldOr(edits, "file_path", data_.file_path_);
    data_.file_max_size_mb_ =
        fieldOr(edits, "file_max_size_mb", data_.file_max_size_mb_);
    data_.file_rotate_count_ =
        fieldOr(edits, "file_rotate_count", data_.file_rotate_count_);
    data_.flush_level_ = fieldOr(edits, "flush_level", data_.flush_level_);
    data_.flush_every_sec_ =
        fieldOr(edits, "flush_every_sec", data_.flush_every_sec_);
    APP_LOG_INFO("Log settings updated");
    //notifyChange("日志设置已更新");
    }

} // namespace app::cfg_management
