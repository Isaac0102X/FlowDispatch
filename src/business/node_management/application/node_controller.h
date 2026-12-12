#pragma once

#include "../infrastructure/subscription_update_ports.h"
#include "../infrastructure/subscription_repository.h"

namespace app::business::node_management::application {

using namespace app::business::node_management::infrastructure;
using UpdateSuccess = bool;

class NodeController
    {
public:
    NodeController(SubscriptionRepository &subscriptions)
        : subscriptions_(subscriptions)
        {
        }

    // Returns true only when the whole update flow reports success.
    UpdateSuccess updateSubscription(
        const SubscriptionId &id, FetchMode mode = FetchMode::Direct, UpdateTrigger trigger = UpdateTrigger::Manual);

private:
    SubscriptionRepository &subscriptions_;
    SubscriptionFetcher* fetcher_;
    NodeLinkParser* parser_;
    ProxyCore* core_;
    NodeRepository* nodes_;
    };

} // namespace app::business::node_management::infrastructure
