// i_config_store.h — 配置存储抽象（适配器目标）。
// 业务代码只面对 FieldMap，不知道也不关心后端是 json / ini / sqlite。
#pragma once

#include "infra/config/config_field.h"

#include <string>
#include <string_view>
#include <vector>

namespace app::infra::config {

enum class RemoveResult
    {
    Removed,
    NotFound,
    Failed,
    };

class IConfigStore
    {
public:
    virtual ~IConfigStore() = default;

    virtual FieldMap load(std::string_view section) const = 0;

    virtual void save(std::string_view section, const FieldMap &fields) = 0;

    virtual bool exists(std::string_view section) const = 0;

    // 枚举某个目录下"已存在的用户配置段"（只含 *.json，不含 *.default.json
    // 模板）。 返回的字符串是可直接传给 load() 的完整 section id，例如
    // "scheduled_tasks/tasks/a"。
    // 这是为"运行期数量不定的配置"准备的能力（任务 / 插件 / 账号 …）：
    // 它们的集合无法在编译期通过 ConfigRegistry
    // 静态注册，只能由持有者按需枚举。 prefix 必须是目录（不带结尾斜杠 /
    // 不带扩展名），不递归子目录。
    virtual std::vector<std::string> list(std::string_view prefix) const = 0;

   // 删除某段的用户配置文件（出厂模板不动），返回是否确实删除了文件。
   // 语义上等价于"这段配置不再存在"；不存在时返回 false
   // 也不影响调用方继续清理内存状态。
    virtual RemoveResult remove(std::string_view section) = 0;

    // 落盘（如需立即持久化；目录式存储的 save 已即时落盘，故默认空实现）
    virtual void flush() = 0;
    };

} // namespace app::infra::config
