#include "node.h"

// #include <algorithm>
// #include <cctype>
#include <string_view>

namespace{

//"bean"字段
const nlohmann::json &configObject(const nlohmann::json &fields)
    {
    if (fields.is_object())
        {
        const auto it = fields.find("bean");
        if (it != fields.end() && it->is_object())
            {
            return *it;
            }
        }
    return fields;
    }

std::string stringField(const nlohmann::json &object, std::string_view name)
    {
    const auto it = object.find(std::string{name});
    if (it == object.end() || !it->is_string())
        {
        return {};
        }
    return it->get<std::string>();
    }

std::string extractCredential(const std::string &protocol,
                              const nlohmann::json &raw_fields)
    {
    const auto &fields = configObject(raw_fields);

    // V1 matching heuristic. Protocol schemas may need refinement as parsers
    // are implemented.
    if (protocol == "vmess" || protocol == "vless")
        {
        auto value = stringField(fields, "uuid");
        if (value.empty())
            value = stringField(fields, "id");
        return value;
        }
    if (protocol == "ss" || protocol == "shadowsocks" || protocol == "trojan" ||
        protocol == "hysteria2")
        {
        return stringField(fields, "password");
        }

    // Unknown protocol: do not guess between fields with different semantics.
    return {};
    }

} // namespace

namespace app::business::node_management::domain{

Node::Node(NodeId id, std::optional<SubscriptionId> subscription_id,
           std::string protocol, std::string address, std::uint16_t port,
           ProtocolConfig protocol_config)
    : id_(std::move(id)), subscription_id_(std::move(subscription_id)),
      protocol_(std::move(protocol)), address_(std::move(address)), port_(port),
      protocol_config_(std::move(protocol_config))
    {
    }

NodeIdentityKey Node::identityKey() const
    {
    return NodeIdentityKey{
        protocol_, address_, port_,
        extractCredential(protocol_, protocol_config_.fields_)};
    }

Node Node::assignId(NodeId id) const
    {
    Node copy = *this;
    copy.id_ = std::move(id);
    return copy;
    }

}//namespace app::business::node_management::domain
