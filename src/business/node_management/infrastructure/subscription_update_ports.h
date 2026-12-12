#pragma once

#include "../domain/node.h"
#include "../domain/subscription.h"

#include <optional>
#include <string>
#include <vector>

namespace app::business::node_management::infrastructure{

using namespace app::business::node_management::domain;

enum class FetchMode { Direct, Proxy };
enum class UpdateTrigger { Manual, Scheduled };

class SubscriptionFetcher
    {
public:
    virtual ~SubscriptionFetcher() = default;
    virtual std::string fetch(
        const Subscription &subscription, FetchMode mode) = 0;
    };

class NodeLinkParser
    {
public:
    virtual ~NodeLinkParser() = default;
    // Returns successfully parsed nodes. Throw SubscriptionParseError for an
    // unusable payload.
    virtual std::vector<Node> parse(const std::string &raw_data,
        const SubscriptionId &source_subscription) = 0;
    };

class ProxyCore
    {
public:
    virtual ~ProxyCore() = default;
    virtual std::optional<NodeId> activeNodeId() const = 0;
    };

class NodeRepository
    {
public:
    virtual ~NodeRepository() = default;
    virtual const Node *findById(const NodeId &id) const = 0;
    virtual void replaceSubscriptionNodes(const SubscriptionId &subscription_id,
        std::vector<Node> new_nodes,
        std::optional<NodeId> protected_node_id) = 0;
    };

} // app::business::node_management::infrastructure
