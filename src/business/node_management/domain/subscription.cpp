#include "subscription.h"
#include <format>

#include <ctime>
#include <iomanip>
#include <sstream>

namespace app::business::node_management::domain {

std::string subscriptionFileStem(const SubscriptionId &id)
    {
    return id.toString(SubscriptionId::StringFormat::Id128);
    }

std::string subscriptionSectionId(const SubscriptionId &id)
    {
    return std::string(kSubscriptionSectionPrefix) + subscriptionFileStem(id);
    }

std::optional<SubscriptionId> parseSubscriptionFileName(std::string_view stem)
    {
    if (const auto id = SubscriptionId::fromString(stem);
        stem.size() != 32 || !id || id->toString(SubscriptionId::StringFormat::Id128) != stem)
        return std::nullopt;
    else
        return id;
    }

std::string nowText()
    {
    using namespace std::chrono;
    return std::format("{:%Y-%m-%d %H:%M:%S}", zoned_time{current_zone(), system_clock::now()});
    }

std::optional<DateTime> parseTimeText(std::string_view text) {
    // 先按长度挡一道：nowText() 的输出固定 19 个字符（"YYYY-MM-DD HH:MM:SS"）。
    // 这同时拒绝掉 "2026-1-1 0:0:0" 这类松散写法 —— 同一个字段若允许多种形状，
    // 以后每处比较都得先想"这种写法认不认"，不如在入口就只认一种。
    if (text.size() != 19) return std::nullopt;

    std::tm tm{};
    std::istringstream in{std::string(text)};
    in >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
    // get_time 解析失败时会置 failbit，此时 tm 只是半成品，不能交给 mktime
    if (in.fail()) return std::nullopt;
    // 格式串只匹配前 19 个字符，剩下的内容会留在流里；还有剩余就说明输入不规范
    if (in.rdbuf()->in_avail() != 0) return std::nullopt;

           // 按本地时间解释，与 nowText() 里的 localtime 对称，往返不产生时区偏移
    tm.tm_isdst = -1;         // 让 mktime 自己判断夏令时，不要用零初始化的"非夏令时"
    std::tm normalized = tm;  // mktime 会就地归一化入参，留一份原值用来比对
    const std::time_t t = std::mktime(&normalized);
    if (t == static_cast<std::time_t>(-1)) return std::nullopt;

           // 归一化检测：mktime 把 "2 月 30 日"改成 3 月 2 日、把 "25 点"改成次日 1 点。
           // 字段被改过，就说明用户写的不是一个真实存在的时间点，不能当成合法输入。
    if (normalized.tm_year != tm.tm_year || normalized.tm_mon != tm.tm_mon ||
            normalized.tm_mday != tm.tm_mday || normalized.tm_hour != tm.tm_hour ||
            normalized.tm_min != tm.tm_min || normalized.tm_sec != tm.tm_sec) {
        return std::nullopt;
        }
    return std::chrono::system_clock::from_time_t(t);
    }

std::string normalizeSubscriptionName(std::string name)
    {
    return name.empty() ? std::string(kFallbackName) : std::move(name);
    }

}