// json_config_store.cpp — nlohmann/json 实现。全工程唯一直接 include nlohmann
// 的地方。 具体设计理由（模板/用户分离、合并规则、原子写）见同名 .h
// 的顶部说明。
#include "adapters/json/json_config_store.h"

#include "infra/logging/log.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <exception>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

#ifdef _WIN32
// Windows 的原子替换需要 Win32 API（std::filesystem::rename
// 不能覆盖已存在文件）
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace app::adapters{

namespace fs = std::filesystem;
using json_t = nlohmann::json;
using namespace app::infra::config;

JsonConfigStore::JsonConfigStore(fs::path config_dir)
    : root_dir_(std::move(config_dir))
    {
    }
JsonConfigStore::~JsonConfigStore() = default;

fs::path JsonConfigStore::sectionBase(std::string_view section) const
    {
    // section 形如
    // "scheduled_tasks/task_config"，拼接后作为相对路径保留子目录层级
    return root_dir_ / fs::path(std::string(section));
    }

fs::path JsonConfigStore::userFile(std::string_view section) const
    {
    return fs::path(sectionBase(section).string() + ".json");
    }

fs::path JsonConfigStore::templateFile(std::string_view section) const
    {
    return fs::path(sectionBase(section).string() + ".default.json");
    }

// ---- 中立 FieldMap <-> json 转换（唯一接触 nlohmann 结构的地方）----
namespace{

FieldMap jsonToFields(const json_t &obj)
    {
    FieldMap fm;
    if (!obj.is_object())
        return fm;
    for (auto it = obj.begin(); it != obj.end(); ++it)
        {
        const json_t &v = it.value();
        if (v.is_boolean())
            fm[it.key()] = v.get<bool>();
        else if (v.is_number_integer())
            //遇到超大无符号整数（> 2⁶³）理论上抛 nlohmann `type_error`
            //实际要用户手改出这种值才会触发，可以忽略，也可以顺手补
            fm[it.key()] = v.get<std::int64_t>();
        else if (v.is_number_float())
            fm[it.key()] = v.get<double>();
        else if (v.is_string())
            fm[it.key()] = v.get<std::string>();
        else if (v.is_null())
            fm[it.key()] = FieldValue{};
        else
            fm[it.key()] =
                v.dump(); // 嵌套对象/数组降级为字符串（当前业务全标量）
        }
    return fm;
    }

json_t fieldsToJson(const FieldMap &fm)
    {
    json_t obj = json_t::object();
    for (const auto &[k, fv] : fm)
        {
        std::visit([&](const auto &v)
        {
            using decayed_type_t = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<decayed_type_t, std::nullptr_t>)
                obj[k] = nullptr;
            else if constexpr (std::is_same_v<decayed_type_t, bool>)
                obj[k] = v;
            else if constexpr (std::is_same_v<decayed_type_t, std::int64_t>)
                obj[k] = v;
            else if constexpr (std::is_same_v<decayed_type_t, double>)
                obj[k] = v;
            else
                obj[k] = v; // std::string
        }, fv.v_);
        }
    return obj;
    }

// 读取原始 json 对象（用于写回时保留未提交字段的原始结构）。
// 文件不存在是常态（首次运行 / 该段尚无用户配置），返回空对象即可，不打日志。
json_t readJsonObject(const fs::path &path)
    {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs)
        return json_t::object();
    try
        {
        json_t j = json_t::parse(ifs);
        return j.is_object() ? j : json_t::object();
        }
    catch (const std::exception &e)
        {
        // 文件损坏（例如手工编辑出错）：本次按空对象继续启动，保证程序可用；
        // 下次写回会用合法内容替换该文件（此处显式告警，便于支持人员定位）。
        APP_LOG_WARN("fail to parse cfg file，this time treat it as empty cfg：{}（{}）",
            path.string(), e.what());
        return json_t::object();
        }
    }

FieldMap readFields(const fs::path &path)
    {
    return jsonToFields(readJsonObject(path));
    }

// 原子写文本：写 <target>.tmp -> 关闭（数据落到 OS）-> 原子替换 target。
// 崩溃安全性：任何时刻正式文件要么是旧的完整内容，要么是新的完整内容，不会出现半截
// JSON。
bool atomicWriteText(const fs::path &target, const std::string &text)
    {
    const fs::path tmp = fs::path(target.string() + ".tmp");

        // 1) 写临时文件
        {
        std::ofstream ofs(tmp, std::ios::binary | std::ios::trunc);
        if (!ofs)
            {
            APP_LOG_ERROR("can't create temporary cfg file while saving cfg：{}", tmp.string());
            return false;
            }
        ofs.write(text.data(), static_cast<std::streamsize>(text.size()));
        ofs.flush();
        if (!ofs)
            {
            ofs.close();
            std::error_code ec;
            fs::remove(tmp, ec);
            APP_LOG_ERROR("fail to write temporary cfg file：{}", tmp.string());
            return false;
            }
        }

    // 2) 原子替换（平台差异在这里，其余逻辑完全一致）
#ifdef _WIN32
    // std::filesystem::rename 在 Windows 上不能覆盖已存在文件，用 MoveFileExW：
    // MOVEFILE_REPLACE_EXISTING 原子替换；MOVEFILE_WRITE_THROUGH
    // 等待落盘再返回。
    if (!::MoveFileExW(tmp.native().c_str(), target.native().c_str(),
            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        {
        const unsigned long err = ::GetLastError();
        std::error_code ec;
        fs::remove(tmp, ec); // 清理临时文件，不留下垃圾
        APP_LOG_ERROR(
            "原子替换配置文件失败（Win32 错误 {}）：{}", err, target.string());
        return false;
        }
#else
    // POSIX：同一目录内 rename 覆盖同名文件是原子操作
    std::error_code ec;
    fs::rename(tmp, target, ec);
    if (ec)
        {
        std::error_code ec2;
        fs::remove(tmp, ec2);
        APP_LOG_ERROR(
            "atomic replacing cfg file failed：{}（{}）", target.string(), ec.message());
        return false;
        }
#endif
    return true;
    }

} // namespace

FieldMap JsonConfigStore::load(std::string_view section) const
    {
    std::lock_guard<std::mutex> lk(mutex_);

    // 低优先级：出厂模板（v1.1 新增字段的默认值就写在这里，随包分发）
    FieldMap merged = readFields(templateFile(section));

    // 高优先级：用户配置（只覆盖用户显式写过的字段，其余保留模板默认）
    // 这正是"老用户 config.json
    // 缺新字段"的解法：字段级合并，而不是整文件取其一。
    for (const auto &[k, v] : readFields(userFile(section)))
        merged[k] = v;

    return merged; // 模板也没有 ->
                   // 空表，由配置段内置默认值兜底（开发环境无需模板）
    }

void JsonConfigStore::save(std::string_view section, const FieldMap &fields)
    {
    std::lock_guard<std::mutex> lk(mutex_);

    const fs::path path = userFile(section);
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);

    // 1) 读现有用户文件的原始 json：保留本次没提交的字段
    //    （旧版本字段、手工添加字段、未知嵌套结构都不丢；出厂模板从不参与写回）
    json_t obj = readJsonObject(path);

    // 2) 只覆盖本次提交的键
    const json_t patch = fieldsToJson(fields);
    for (auto &[k, v] : patch.items())
        obj[k] = v;

    // 3) 原子替换，避免崩溃留下半截 JSON
    if (!atomicWriteText(path, obj.dump(2) + "\n"))
        {
        throw std::runtime_error("failed to write cfg file：" + path.string());
        }
    }

bool JsonConfigStore::exists(std::string_view section) const
    {
    std::lock_guard<std::mutex> lk(mutex_);
    std::error_code ec;
    return fs::exists(userFile(section), ec);
    }

std::vector<std::string> JsonConfigStore::list(std::string_view prefix) const
    {
    std::lock_guard<std::mutex> lk(mutex_);

    const fs::path dir =
            prefix.empty() ? root_dir_ : root_dir_ / fs::path(std::string(prefix));
    std::vector<std::string> out;

    std::error_code ec;
    if (!fs::is_directory(dir, ec))
        return out; // 目录还没建 = 一个实例都没有，属正常状态

    for (const auto &entry : fs::directory_iterator(dir, ec))
        {
        if (ec)
            break;
        if (!entry.is_regular_file(ec))
            continue;

        const std::string name = entry.path().filename().string();
        const std::string_view name_view(name);

        // 只要 *.json；*.default.json
        // 是随包分发的出厂模板，不能被当成"已存在的实例"
        if (!name_view.ends_with(".json"))
            continue;
        if (name_view.ends_with(".default.json"))
            continue;

        //去掉 ".json" 得到 stem，再拼回完整 section id（与 load()
        //收到的形状一致）
        const std::string stem(name_view.substr(
                0, name_view.size() - std::string_view(".json").size()));
        out.push_back(prefix.empty() ? stem : std::string(prefix) + "/" + stem);
        }

    std::sort(out.begin(), out.end()); // 稳定输出，日志/测试比对时可复现
    return out;
    }

RemoveResult JsonConfigStore::remove(std::string_view section)
    {
    std::lock_guard<std::mutex> lk(mutex_);
    std::error_code ec;
    // fs::remove 在"文件不存在"时返回 false 且不设置 ec；真正的 IO 失败（权限 /
    // 占用） 才设置
    // ec。这两种情况必须分开报告，否则调用方无法判断内存该不该清。
    const bool removed = fs::remove(userFile(section), ec);
    if (ec)
        return RemoveResult::Failed;
    return removed ? RemoveResult::Removed : RemoveResult::NotFound;
    }

} // namespace app::adapters
