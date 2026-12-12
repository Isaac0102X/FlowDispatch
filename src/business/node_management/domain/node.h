#pragma once

#include "subscription.h"
#include "../infrastructure/protocol_config.h"

#include <cstdint>
#include <optional>
#include <string>

namespace app::business::node_management::domain{

struct NodeIdentityKey
    {
    std::string protocol_;
    std::string address_;
    std::uint16_t port_{};
    std::string credential_;
    auto operator<=>(const NodeIdentityKey &) const = default;
    };

using NodeId = MyUuid;

class Node
    {
public:
    Node(NodeId id, std::optional<SubscriptionId> subscription_id,
         std::string protocol, std::string address, std::uint16_t port,
         ProtocolConfig protocol_config);

    const NodeId &id() const noexcept { return id_; }
    const std::optional<SubscriptionId> &subscriptionId() const noexcept
        {
        return subscription_id_;
        }
    const std::string &protocol() const noexcept { return protocol_; }
    const std::string &address() const noexcept { return address_; }
    std::uint16_t port() const noexcept { return port_; }
    const ProtocolConfig &protocolConfig() const noexcept
        {
        return protocol_config_;
        }

    NodeIdentityKey identityKey() const;

    // Returns a value copy with a replacement persistent ID; does not mutate
    // this object.
    Node assignId(NodeId id) const;
    void detachFromSubscription() noexcept { subscription_id_.reset(); }

private:
    NodeId id_;
    std::optional<SubscriptionId> subscription_id_;
    std::string protocol_;
    std::string address_;
    std::uint16_t port_{};
    ProtocolConfig protocol_config_;
    };

}//namespace app::business::node_management::domain