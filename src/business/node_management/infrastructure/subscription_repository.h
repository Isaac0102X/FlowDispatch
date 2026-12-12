
#pragma once

#include "../domain/subscription.h"
#include "infra/config/i_config_store.h"

#include <cstddef>
#include <map>
#include <string>
#include <vector>


namespace app::business::node_management::infrastructure{

using namespace app::business::node_management::domain;

//making code more readable by using type aliases and constants for task operation results and presence
using SubscriptionOpResult = bool;
inline constexpr SubscriptionOpResult kApplied = true;
inline constexpr SubscriptionOpResult kSubscriptionMissing = false;

using SubscriptionPresence = bool;
inline constexpr SubscriptionPresence kPresent = true;
inline constexpr SubscriptionPresence kAbsent = false;

enum class DeleteOutcome
    {
    Removed,
    NotFound,
    Failed
    };

class SubscriptionRepository
    {
public:
    explicit SubscriptionRepository(app::infra::config::IConfigStore &store);

    void reload();

    std::vector<app::business::node_management::domain::Subscription> snapshot() const;

    std::size_t size() const { return subscriptions_.size(); }

    SubscriptionPresence contains(const SubscriptionId &id) const;

    SubscriptionId create(std::string display_name);

    // 返回 NotFound =
    // 本来就不存在（"让这个任务不存在"这个意图已经达成，不算失败）。 返回
    // Failed = 任务存在但文件删不掉：此时内存里保留它，否则磁盘上的文件会在下次
    // reload 时把任务"复活"，用户会以为删除按钮失效。
    DeleteOutcome remove(const SubscriptionId &id);

    SubscriptionOpResult markRun(const SubscriptionId &id);

    std::vector<app::infra::config::UiField> uiFields(const SubscriptionId &id) const;

    SubscriptionOpResult applyFields(
        const SubscriptionId &id, const app::infra::config::FieldMap &edits);

    Subscription& require(const SubscriptionId &id);
    const Subscription& require(const SubscriptionId &id) const;
private:

    void commit(Subscription def);

    void persist(const Subscription &def) const;

    app::infra::config::IConfigStore &store_;

    std::map<SubscriptionId, Subscription> subscriptions_;
    };

} // namespace  app::business::node_management::infrastructure
