#include "cfg_management/config_registry.h"
#include "infra/logging/log.h"

namespace app::cfg_management{

using namespace app::infra::config;

void ConfigRegistry::registerSection(IConfigSection &sec)
    {
    sections_[std::string(sec.id())] = &sec;
    }

IConfigSection *ConfigRegistry::find(std::string_view id) noexcept
    {
    const auto it = sections_.find(std::string(id));
    return it == sections_.end() ? nullptr : it->second;
    }

const IConfigSection *ConfigRegistry::find(std::string_view id) const noexcept
    {
    const auto it = sections_.find(std::string(id));
    return it == sections_.end() ? nullptr : it->second;
    }

void ConfigRegistry::loadAll(const IConfigStore &store)
    {
    // 与 saveMissing 对称：一段读失败（模板损坏、字段类型不符、实现层抛异常）
    // 不该让整个程序起不来 —— 该段保持自己的内置默认值继续运行，
    // 用户在界面上改一次就会写出一份合法配置。
    // 反过来说，如果不逐段 catch，任一"坏段"都会让启动直接失败，
    // 而用户此时连把所有配置改回来的入口（界面）都看不到。
    for (auto &[id, sec] : sections_)
        {
        try
            {
            sec->loadFrom(store);
            }
        catch (const std::exception &e)
            {
            APP_LOG_WARN(
                "配置段 '{}' 加载失败，本次使用内置默认值：{}", id, e.what());
            }
        }
    }

// void ConfigRegistry::saveAll(IConfigStore &store)
//     {
//     for (auto &[id, sec] : sections_)
//         sec->saveTo(store);
//     }

void ConfigRegistry::saveMissing(IConfigStore &store)
    {
    for (auto &[id, sec] : sections_)
        {
        if (store.exists(id))
            continue; // 用户已经有一份：保持原样，绝不动它
        // 首次运行：此时 sec 已完成 loadFrom，saveTo 写出的是"当前有效值"
        // （用户配置不存在 -> load 来自模板；模板也不存在 ->
        // 来自该段内置默认）。
        //
        // 逐段 catch：这也是"调用方就地处理"的场景 —— 某一段写不进去（目录只读
        // / 磁盘满）
        // 不该让整个程序起不来。该段本次就用内置默认值运行，用户下次改配置时会再尝试写盘。
        try
            {
            sec->saveTo(store);
            APP_LOG_INFO(
                "首次运行：已生成用户配置段 '{}'（此后升级不会再覆盖它）", id);
            }
        catch (const std::exception &e)
            {
            APP_LOG_WARN("首次生成用户配置段 '{}' 失败，本次使用内置默认值：{}",
                id, e.what());
            }
        }
    }

std::vector<std::string_view> ConfigRegistry::ids() const
    {
    std::vector<std::string_view> out;
    out.reserve(sections_.size());
    for (const auto &[id, sec] : sections_)
        out.push_back(id);
    return out;
    }

} // namespace app::cfg_management
