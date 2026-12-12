#pragma once

#include <chrono>
#include <string>

#include "../infrastructure/my_uuid.h"

namespace app::business::node_management::domain {

using DateTime = std::chrono::system_clock::time_point;

inline constexpr std::string_view kSubscriptionDir = "subscription";
inline constexpr std::string_view kSubscriptionSectionPrefix = "subscription/";
inline constexpr std::string_view kFallbackName = "independent";

using SubscriptionId = MyUuid;

struct Subscription
    {
    SubscriptionId id_;
    bool enabled_ = true;
    std::string display_name_ = std::string(kFallbackName);
    std::string url_;
    std::string last_update_{};
    bool is_updating_{false};
    // std::string data_usaed_{};
    // std::string expire_date_{};
    };

std::string subscriptionFileStem(const SubscriptionId &id);

std::string subscriptionSectionId(const SubscriptionId &id);

std::optional<SubscriptionId> parseSubscriptionFileName(std::string_view stem);

std::string nowText();

std::optional<DateTime> parseTimeText(std::string_view text);

std::string normalizeSubscriptionName(std::string name);

} // namespace app::business::node_management::domain
