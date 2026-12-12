#include "node_controller.h"
#include "errors.h"
#include "infra/logging/log.h"

#include <algorithm>
#include <exception>
#include <string>
#include <utility>
#include <vector>

namespace app::business::node_management::application {

UpdateSuccess NodeController::updateSubscription(const SubscriptionId &id,
                                        FetchMode mode, UpdateTrigger trigger)
    {
    try
        {
        auto && subscription = subscriptions_.require(id);

        if(subscription.is_updating_)
            {
            APP_LOG_WARN("Subscription {} is already updating, skipping update", subscription.display_name_);
            return false;
            }
        subscription.is_updating_ = true;

        // Fetch and parse before mutating repository state: fetch/parse
        // failures leave old nodes intact.
        const std::string raw_data = fetcher_->fetch(subscription, mode);
        std::vector<Node> new_nodes = parser_->parse(raw_data, subscription.id_);
        if (new_nodes.empty())
            {
            throw NoValidNodesError{};
            }

        std::optional<NodeId> protected_node_id;
        if (const auto active_id = core_->activeNodeId())
            {
            const Node *old_active = nodes_->findById(*active_id);
            if (old_active != nullptr &&
                old_active->subscriptionId() == subscription.id_)
                {
                const NodeIdentityKey old_key = old_active->identityKey();
                const auto match =
                    std::find_if(new_nodes.begin(), new_nodes.end(),
                                 [&old_key](const Node &candidate)
                { return candidate.identityKey() == old_key; });

                if (match != new_nodes.end())
                    {
                    //activeNode is in new nodes list, id retains
                    *match = match->assignId(old_active->id());
                    }
                else
                    {
                    //mark the running node as protected
                    protected_node_id = old_active->id();
                    }
                }
            }

        nodes_->replaceSubscriptionNodes(subscription.id_, std::move(new_nodes),
                                        protected_node_id);

        subscriptions_.markRun(subscription.id_);
        //refreshNodeList();
        subscription.is_updating_ = false;
        return true;
        }
    catch (const SubscriptionUpdateError &e)
        {
        APP_LOG_ERROR("Subscription update failed: {}", e.what());
        //如果直连方式更新失败，可以在此回退为代理方式更新
        }
    catch (const std::exception &e)
        {
        APP_LOG_ERROR("Unexpected subscription update failure: {}", e.what());
        }
    catch (...)
        {
        APP_LOG_ERROR("Unknown non-standard exception while updating subscription.");
        }
    return false;
    }

} // namespace app::business::node_management::application