
#pragma once

#include "subscription_repository.h"
#include "infra/config/i_config_section.h"

#include <string>
#include <string_view>

namespace app::business::node_management::infrastructure{

class SubscriptionSection final : public app::infra::config::IConfigEditor
    {
public:
    SubscriptionSection(SubscriptionRepository &repo, SubscriptionId subscription_id);

    std::string_view id() const noexcept override { return section_id_; }

    std::vector<infra::config::UiField> uiFields() const override;

    void apply(const app::infra::config::FieldMap &edits,
        app::infra::config::IConfigStore &store) override;

private:
    SubscriptionRepository &repo_;
    SubscriptionId subscription_id_;
    std::string section_id_;
    };

} // app::business::node_management::infrastructure
