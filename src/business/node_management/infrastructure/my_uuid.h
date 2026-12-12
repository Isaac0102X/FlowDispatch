// MyUuid.hpp — 16 字节（128 位）唯一标识，仿 Qt QUuid
// 的风格自写，header-only、全局命名空间。
//
// ============================
// 本次对原稿的调整（都是"不合理之处"，不是风格偏好）============================
// 1) 去掉 valid_ 标志 / isValid() / explicit MyUuid(std::string_view)。
//    原稿里"解析失败"被表示成一个对象状态（bytes 全零 + valid_ =
//    false），于是：
//      - 每次拷贝、比较、放进 map 都要考虑"无效但存在"这个第三态；
//      - operator<=> 与 std::hash 都被迫把 valid_
//      掺进比较/哈希里（否则两个不同对象可能相等）；
//      - 构造一个"假 UUID"不会失败，错误被延后到某个 isValid() 检查点，容易漏。
//    按"没有值用 optional 表达、其余用异常"的约定，解析失败应该是 fromString()
//    返回 std::nullopt，
//    而不是造一个坏对象。于是本类只剩两种状态：有效值、null（全零）。
// 2) 删掉 toBytes()：它与 toRfc4122()
// 完全相同，两个名字同一语义只会让人犹豫该用哪个。 3) fromString() 保持返回
// std::optional<MyUuid>（"字符串不是 UUID"是合法、可预期的高频缺值）。
//
// 仍然保留：默认构造（null UUID，等价 QUuid
// 的默认构造）、isNull()、createUuid()、
//          toString(三种格式，默认带大括号与 Qt
//          一致)、字节/数值视图、<=>/==、std::hash。
#pragma once

#include <array>
#include <compare>
#include <cstdint>
#include <functional>
#include <optional>
#include <ostream>
#include <random>
#include <span>
#include <string>
#include <string_view>

class MyUuid
    {
public:
    using Bytes = std::array<std::uint8_t, 16>;

    enum class StringFormat
        {
        WithBraces,    // 标准 36 字符形式外包一对大括号
        WithoutBraces, // 标准 36 字符形式，不带大括号
        Id128          // 32 个连续十六进制字符，不带分隔符
        };

    // 用两个 64 位半部表示 128 位数值，避免公开 API 依赖编译器扩展。
    struct UInt128
        {
        std::uint64_t hi; // 数值的高 64 位
        std::uint64_t lo; // 数值的低 64 位
        friend auto operator<=>(
            const UInt128 &, const UInt128 &) noexcept = default;
        };

    // 默认构造 = null UUID（全零）。这是一个合法值，不是"无效值"：
    // 需要表达"没有 UUID"时请用 std::optional<MyUuid>。
    constexpr MyUuid() noexcept : bytes_{} {}

    // ---------- 生成 ----------

    // 生成版本 4 UUID。mt19937_64 适用于普通唯一标识用途，不是密码学随机源；
    // 不要将生成结果用作令牌、密钥或其他安全凭证。
    // 初始化随机源可能抛异常（std::random_device 取不到熵）—— 这是真正的失败，
    // 交由调用方按异常处理，不塞进返回值。
    static MyUuid createUuid()
        {
        static thread_local std::mt19937_64 engine = makeEngine();
        const std::uint64_t hi = engine();
        const std::uint64_t lo = engine();

        Bytes b{};
        for (int i = 0; i < 8; ++i)
            {
            b[i] = static_cast<std::uint8_t>(hi >> (56 - 8 * i));
            b[8 + i] = static_cast<std::uint8_t>(lo >> (56 - 8 * i));
            }
        // UUID 版本字段位于第 6 字节的高 4 位。
        b[6] = static_cast<std::uint8_t>((b[6] & 0x0F) | 0x40);
        // variant 字段最高两位设为 RFC 4122/9562 定义的 10。
        b[8] = static_cast<std::uint8_t>((b[8] & 0x3F) | 0x80);
        return fromBytes(b);
        }

    // ---------- 构造辅助 ----------

    static MyUuid fromBytes(const Bytes &b) noexcept
        {
        MyUuid u;
        u.bytes_ = b;
        return u;
        }

    // span 的固定长度使接口明确要求 16 字节；调用方仍须保证其指向有效存储。
    static MyUuid fromBytes(std::span<const std::uint8_t, 16> bytes) noexcept
        {
        Bytes b{};
        for (std::size_t i = 0; i < 16; ++i)
            b[i] = bytes[i];
        return fromBytes(b);
        }

    // 按网络字节序构造：hi 对应前 8 字节，lo 对应后 8 字节。
    static MyUuid fromUInt64Pair(std::uint64_t hi, std::uint64_t lo) noexcept
        {
        Bytes b{};
        for (int i = 0; i < 8; ++i)
            {
            b[i] = static_cast<std::uint8_t>(hi >> (56 - 8 * i));
            b[8 + i] = static_cast<std::uint8_t>(lo >> (56 - 8 * i));
            }
        return fromBytes(b);
        }

    // 字符串 -> UUID。只接受三种完整格式（32 位纯十六进制 / 36 位标准带连字符 /
    // 38 位带大括号）。 解析失败返回
    // std::nullopt：这是"没有值"，不是异常，调用方一个 if 就能处理。
    static std::optional<MyUuid> fromString(std::string_view s) noexcept
        {
        if (auto b = parse(s))
            return fromBytes(*b);
        return std::nullopt;
        }

    // ---------- 状态查询 ----------

    bool isNull() const noexcept
        {
        for (auto x : bytes_)
            {
            if (x != 0)
                return false;
            }
        return true;
        }

    // ---------- 字符串 ----------

    std::string toString(StringFormat fmt = StringFormat::WithBraces) const
        {
        static constexpr char hex[] = "0123456789abcdef";
        std::string out;
        out.reserve(38);

        if (fmt == StringFormat::WithBraces)
            out.push_back('{');
        for (int i = 0; i < 16; ++i)
            {
            if (fmt != StringFormat::Id128 &&
                (i == 4 || i == 6 || i == 8 || i == 10))
                {
                out.push_back('-');
                }
            out.push_back(hex[bytes_[i] >> 4]);
            out.push_back(hex[bytes_[i] & 0x0F]);
            }
        if (fmt == StringFormat::WithBraces)
            out.push_back('}');
        return out;
        }

    // ---------- 二进制 / 数值 ----------

    // 按 RFC 4122/9562 网络字节序返回固定 16 字节。
    Bytes toRfc4122() const noexcept { return bytes_; }

    // 大端前 8 字节
    std::uint64_t high64() const noexcept
        {
        std::uint64_t v = 0;
        for (int i = 0; i < 8; ++i)
            v = (v << 8) | bytes_[i];
        return v;
        }

    // 大端后 8 字节
    std::uint64_t low64() const noexcept
        {
        std::uint64_t v = 0;
        for (int i = 8; i < 16; ++i)
            v = (v << 8) | bytes_[i];
        return v;
        }

    // 将 16 字节按大端解释为无符号 128 位数值，高低半部可分别读取。
    UInt128 toUInt128() const noexcept { return UInt128{high64(), low64()}; }

    // ---------- 比较 ----------

    // 只比 16 字节：本类不再存在"无效但存在"的第三态，比较不需要额外标志位。
    friend bool operator==(const MyUuid &a, const MyUuid &b) noexcept
        {
        return a.bytes_ == b.bytes_;
        }

    friend auto operator<=>(const MyUuid &a, const MyUuid &b) noexcept
        {
        return a.bytes_ <=> b.bytes_;
        }

private:
    static int hexVal(char c) noexcept
        {
        if (c >= '0' && c <= '9')
            return c - '0';
        if (c >= 'a' && c <= 'f')
            return c - 'a' + 10;
        if (c >= 'A' && c <= 'F')
            return c - 'A' + 10;
        return -1;
        }

    // 只接受三种完整格式：32 位无分隔符、36 位标准连字符形式、
    // 以及 38 位带大括号形式。拒绝错位/多余分隔符，避免误把畸形输入
    // 当成有效 UUID。
    static std::optional<Bytes> parse(std::string_view s) noexcept
        {
        std::size_t offset = 0;
        std::size_t length = s.size();
        bool hasHyphens = false;

        if (length == 38)
            {
            if (s.front() != '{' || s.back() != '}')
                return std::nullopt;
            offset = 1;
            length = 36;
            hasHyphens = true;
            }
        else if (length == 36)
            {
            hasHyphens = true;
            }
        else if (length != 32)
            {
            return std::nullopt;
            }

        Bytes b{};
        std::size_t byteIndex = 0;
        for (std::size_t i = 0; i < length; ++i)
            {
            const bool isHyphenPosition =
                i == 8 || i == 13 || i == 18 || i == 23;
            if (hasHyphens && isHyphenPosition)
                {
                if (s[offset + i] != '-')
                    return std::nullopt;
                continue;
                }

            const char c = s[offset + i];
            const int v = hexVal(c);
            if (v < 0)
                return std::nullopt;
            if ((byteIndex & 1) == 0)
                {
                b[byteIndex / 2] = static_cast<std::uint8_t>(v << 4);
                }
            else
                {
                b[byteIndex / 2] =
                    static_cast<std::uint8_t>(b[byteIndex / 2] | v);
                }
            ++byteIndex;
            }
        if (byteIndex != 32)
            return std::nullopt;
        return b;
        }

    static std::mt19937_64 makeEngine()
        {
        std::random_device rd;
        std::seed_seq seq{rd(), rd(), rd(), rd(), rd(), rd(), rd(), rd()};
        return std::mt19937_64(seq);
        }

    Bytes bytes_{};
    };

// ---------- std::hash 支持（供 std::unordered_map 等使用） ----------
namespace std{

template <> struct hash<MyUuid>
    {
    size_t operator()(const MyUuid &u) const noexcept
        {
        const auto bytes = u.toRfc4122();
        // FNV-1a 64 位 offset basis。只哈希 16 字节，与 operator== 完全一致。
        std::uint64_t h = 14695981039346656037ull;
        for (auto x : bytes)
            {
            h ^= x;
            h *= 1099511628211ull;
            }
        return static_cast<size_t>(h);
        }
    };

} // namespace std

// ---------- 输出流 ----------
inline std::ostream &operator<<(std::ostream &os, const MyUuid &u)
    {
    return os << u.toString(MyUuid::StringFormat::WithoutBraces);
    }
