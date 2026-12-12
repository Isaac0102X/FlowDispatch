
#include "subscription_section.h"
#include "../application/errors.h"

namespace app::business::node_management::infrastructure{

using namespace app::infra::config;

SubscriptionSection::SubscriptionSection(SubscriptionRepository &repo, MyUuid subscription_id)
    : repo_(repo), subscription_id_(subscription_id), section_id_(subscriptionSectionId(subscription_id))
    {
    if (repo_.contains(subscription_id_) == kAbsent)
        throw SubscriptionNotFoundError(subscription_id_.toString());
    }

std::vector<UiField> SubscriptionSection::uiFields() const
    {
    return repo_.uiFields(subscription_id_);
    }

void SubscriptionSection::apply(const FieldMap &edits, IConfigStore &store)
    {
    (void)store; // 写盘由 repository 持有的那个 store 完成，保证"单一写入入口"

    if (repo_.applyFields(subscription_id_, edits) == kSubscriptionMissing)
        {
        throw SubscriptionNotFoundError(subscription_id_.toString());
        }
    }

} // namespace app::business::scheduled_tasks
