// i_config_section.h — 配置段抽象。每个业务包实现一个段，向 ConfigRegistry
// 自注册。 满足"开闭原则"：新增业务 = 新增段 + 注册一行，不改 core / ui /
// infra。
#pragma once

#include "infra/config/config_field.h"
#include "infra/config/i_config_store.h"

#include <functional>
#include <string_view>

namespace app::infra::config{

// IConfigEditor — 通用弹框依赖的全部能力。
// 弹框不区分背后是静态 json 段，还是运行时才存在的动态集合。
class IConfigEditor
    {
public:
    virtual ~IConfigEditor() = default;

    virtual std::string_view id() const noexcept = 0;

    //override this to provide a list of fields to be displayed in the ui
    //you´d better use it if the config section is dynamic and the fields are not known at compile time
    //but overriding is useless if its related ui is static drawn through qt designer (.ui file)
    virtual std::vector<UiField> uiFields() const { return {}; }

    // 用户确认后：校验 → 更新数据 → 持久化 → 通知业务热更新
    virtual void apply(const FieldMap &edits, IConfigStore &store) = 0;

    // 变更通知：apply 成功后带上变更摘要（纯字符串，不携带任何 UI / Qt 类型），
    // 由上层（如 UI 层）决定如何呈现（弹框 / 状态栏 / 刷新热数据）。
    using ChangeCallback = std::function<void(std::string_view change_summary)>;
    void subscribe(ChangeCallback cb) { on_change_ = std::move(cb); }

protected:
    void notifyChange(std::string_view summary) const
        {
        if (on_change_)
            on_change_(summary);
        }

private:
    ChangeCallback on_change_;
    };

// IConfigSection — 静态配置段：除"可编辑"外，还要能整体载入 / 写回 store。
// 由 ConfigRegistry 在启动时统一 load、在 save_missing 时统一 save。
class IConfigSection : public IConfigEditor
    {
public:
    // 从 store 载入本段 → 反序列化为业务强类型
    virtual void loadFrom(const IConfigStore &store) = 0;
    // 业务强类型 → 写回 store
    virtual void saveTo(IConfigStore &store) const = 0;
    };

} // namespace app::infra::config
