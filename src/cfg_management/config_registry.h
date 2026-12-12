// config_registry.h — 配置注册中心：只登记/查询/分发，不持有任何业务配置细节。
// 这是"开闭原则"的落点：新增业务 = 新增 ConfigSection +
// 注册一行，本类一行不改。
#pragma once

#include "infra/config/i_config_section.h"
#include "infra/config/i_config_store.h"

#include <map>
#include <string>
#include <string_view>
#include <vector>



namespace app::cfg_management {

class ConfigRegistry
    {
    public:
        void registerSection(app::infra::config::IConfigSection &sec);

        app::infra::config::IConfigSection *find(std::string_view id) noexcept;
        const app::infra::config::IConfigSection *
        find(std::string_view id) const noexcept;

        void loadAll(const app::infra::config::IConfigStore &store);

        //void saveAll(app::infra::config::IConfigStore &store);

        void saveMissing(app::infra::config::IConfigStore &store);

        std::vector<std::string_view> ids() const;

    private:
        std::map<std::string, app::infra::config::IConfigSection *, std::less<>>
            sections_;
    };

} // namespace app::cfg_management
