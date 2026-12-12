
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <variant>

namespace app::infra::config{

// 单个标量字段值
struct FieldValue
    {
    using Storage =
        std::variant<std::nullptr_t, bool, std::int64_t, double, std::string>;
    Storage v_{nullptr};

    FieldValue() = default;
    FieldValue(bool b) : v_(b) {}
    FieldValue(std::int64_t i) : v_(i) {}
    FieldValue(int i) : v_(static_cast<std::int64_t>(i)) {} // 方便 int 字面量
    FieldValue(double d) : v_(d) {}
    FieldValue(std::string s) : v_(std::move(s)) {}
    FieldValue(const char *s) : v_(std::string(s)) {}
    };

// 一个配置段的字段表（扁平对象）
using FieldMap = std::map<std::string, FieldValue, std::less<>>;

// UI 表单字段（给不同弹框生成编辑表单）
struct UiField
    {
    std::string key_;
    std::string label_;
    FieldValue value_;
    bool read_only_ = false;
    };

namespace detail{

// 把业务类型 T 映射到 variant 中实际的存储类型
template <typename T>
struct FieldStorage { using type_t = T; };

template <> struct FieldStorage<int>           { using type_t = std::int64_t; };
template <> struct FieldStorage<std::int64_t>  { using type_t = std::int64_t; };
// 其它（bool / double / std::string）默认就是自身，无需特化

template <typename T>
using field_storage_t = typename FieldStorage<T>::type_t;

}//namespace detail

template <typename T>
inline T fieldOr(const FieldMap &m, std::string_view key, T def)
    {
    const auto it = m.find(std::string(key));
    if (it == m.end())
        return def;

    if (const auto *p = std::get_if<detail::field_storage_t<T>>(&it->second.v_))
        return static_cast<T>(*p);
    return def;
    }
    
} // namespace app::infra::config
