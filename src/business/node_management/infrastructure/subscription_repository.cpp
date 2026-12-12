
#include "subscription_repository.h"
#include "../application/errors.h"

#include "infra/logging/log.h"

#include <cassert>
#include <format>
#include <utility>

namespace app::business::node_management::infrastructure{

namespace{

using namespace app::infra::config;

Subscription subscriptionFromFields(const FieldMap &m, const SubscriptionId &id)
    {
    Subscription subscription;
    subscription.id_ = id;
    subscription.enabled_ = fieldOr(m, "enabled", subscription.enabled_);
    subscription.display_name_ =
        normalizeSubscriptionName(fieldOr(m, "display_name", subscription.display_name_));
    subscription.url_ = fieldOr(m, "url", subscription.url_);
    return subscription;
    }

FieldMap subscriptionToFields(const Subscription &subscription)
    {
    FieldMap m;
    m["enabled"] = subscription.enabled_;
    m["display_name"] = subscription.display_name_;
    m["url"] = subscription.url_;
    return m;
    }

} // namespace

SubscriptionRepository::SubscriptionRepository(IConfigStore &store) : store_(store) {}

void SubscriptionRepository::reload()
    {
    subscriptions_.clear();

    for (const std::string &section : store_.list(kSubscriptionDir))
        {
        assert(section.starts_with(kSubscriptionSectionPrefix));

        const std::string_view stem =
            std::string_view(section).substr(kSubscriptionSectionPrefix.size());
        const auto id = parseSubscriptionFileName(stem);
        if (!id)
            {
            APP_LOG_WARN("neglect irrelevant file：{}", section);
            continue;
            }
        subscriptions_[*id] = subscriptionFromFields(store_.load(section), *id);
        }
    }

std::vector<Subscription> SubscriptionRepository::snapshot() const
    {
    std::vector<Subscription> out;
    out.reserve(subscriptions_.size());
    for (const auto &[id, def] : subscriptions_)
        out.push_back(def);
    return out;
    }

SubscriptionPresence SubscriptionRepository::contains(const SubscriptionId &id) const
    {
    return subscriptions_.contains(id);
    }

SubscriptionId SubscriptionRepository::create(std::string display_name)
    {
    const SubscriptionId id = MyUuid::createUuid();

    if(subscriptions_.contains(id))
        throw std::runtime_error("UUID conflict：you could win lottery");

    Subscription subscription;
    subscription.id_ = id;

    subscription.display_name_ = normalizeSubscriptionName(std::move(display_name));

    persist(subscription);
    subscriptions_[id] = subscription;

    return id;
    }

DeleteOutcome SubscriptionRepository::remove(const SubscriptionId &id)
    {
    const auto it = subscriptions_.find(id);
    if (it == subscriptions_.end())
        return DeleteOutcome::NotFound;

    const std::string display_name = it->second.display_name_;

    switch (store_.remove(subscriptionSectionId(id)))
        {
        case app::infra::config::RemoveResult::Removed:
            break;
        case app::infra::config::RemoveResult::NotFound:
            // 内存里有、磁盘上没有：文件已被外部删掉。清内存就达成目的，留条日志便于排查。
            APP_LOG_WARN(
                "任务文件已不存在（可能被外部删除）：{}", subscriptionSectionId(id));
            break;
        case app::infra::config::RemoveResult::Failed:
            // 关键分支：文件还在（被占用 /
            // 无权限）。此时若照样清内存，用户界面里任务消失、
            // 下次启动又从磁盘读回来 ——
            // 表现为"删了又复活"。宁可让这次删除失败并告知用户。
            APP_LOG_ERROR("任务文件删除失败（被占用或无写权限），任务保留：{}",
                subscriptionSectionId(id));
            return DeleteOutcome::Failed;
        }

    subscriptions_.erase(it);
    return DeleteOutcome::Removed;
    }

SubscriptionOpResult SubscriptionRepository::markRun(const SubscriptionId &id)
    {
    const auto it = subscriptions_.find(id);
    // "任务已不存在"是预期状态（批量执行时可能刚被用户删掉），不是错误：
    // 返回 kTaskMissing 让调用方决定记日志/跳过，不打断整批执行。
    if (it == subscriptions_.end())
        return kSubscriptionMissing;

    // 先改副本、落盘成功后再写回内存：persist 抛异常时内存保持旧值（"内存 =
    // 磁盘"）
    Subscription subscription = it->second;
    subscription.last_update_ = nowText();
    persist(subscription);
    it->second = std::move(subscription);

    APP_LOG_DEBUG("任务 '{}' 上次执行时间更新为 {}", it->second.display_name_,
        it->second.last_update_);

    return kApplied;
    }

std::vector<UiField> SubscriptionRepository::uiFields(const SubscriptionId &id) const
    {
    const Subscription &subscription = require(id);

    return  {
                {"display_name", "Name", subscription.display_name_},
                {"enabled", "Enabled", subscription.enabled_},
                {"url", "URL", subscription.url_},
                {"last_run_at", "Last Update(read-only)", subscription.last_update_, true}
            };
    }

SubscriptionOpResult SubscriptionRepository::applyFields(
    const SubscriptionId& id, const FieldMap& edits)
    {
    const auto it = subscriptions_.find(id);
    if (it == subscriptions_.end())
        return kSubscriptionMissing;

    Subscription subscription = it->second;
    subscription.display_name_ =
        normalizeSubscriptionName(fieldOr(edits, "display_name", subscription.display_name_));
    subscription.enabled_ = fieldOr(edits, "enabled", subscription.enabled_);
    subscription.url_ = fieldOr(edits, "url", subscription.url_);
    subscription.last_update_ = fieldOr(edits, "last_run_at", subscription.last_update_);

    commit(std::move(subscription));
    return kApplied;
    }

Subscription& SubscriptionRepository::require(const SubscriptionId &id)
    {
    try {
        return subscriptions_.at(id);
        }
    catch (std::out_of_range &e)
        {
        throw SubscriptionNotFoundError(id.toString());
        }
    }

const Subscription& SubscriptionRepository::require(const SubscriptionId &id) const
    {
    try {
        return subscriptions_.at(id);
        }
    catch (std::out_of_range &e)
        {
        throw SubscriptionNotFoundError(id.toString());
        }
    }

void SubscriptionRepository::commit(Subscription subscription)
    {
    persist(subscription);
    subscriptions_.insert_or_assign(subscription.id_, subscription);
    }

void SubscriptionRepository::persist(const Subscription &subscription) const
    {
    store_.save(subscriptionSectionId(subscription.id_), subscriptionToFields(subscription));
    }

} // app::business::node_management::infrastructure
