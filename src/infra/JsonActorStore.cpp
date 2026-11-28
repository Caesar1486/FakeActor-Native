#include "infra/JsonActorStore.h"

#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>

namespace fakeactor::infra {

namespace {

using nlohmann::json;

constexpr int          kSchemaVersion = 1;
constexpr std::size_t  kMaxFileBytes  = 8U * 1024U * 1024U; // 存档只有几十条记录，8MB 纯属防御

} // namespace

core::Status JsonActorStore::load(std::vector<core::ActorRecord>& out) {
    out.clear();
    if (!std::filesystem::exists(mPath)) {
        return core::Status{}; // 首次启动：空数据不是错误
    }

    std::ifstream file(mPath, std::ios::binary);
    if (!file) {
        if (mLog) mLog->warn("无法读取 " + mPath.string() + "，按空数据启动");
        return core::Status{core::ErrorCode::PersistFailed};
    }
    std::error_code sizeEc;
    auto const      fileSize = std::filesystem::file_size(mPath, sizeEc);
    if (!sizeEc && fileSize > kMaxFileBytes) {
        if (mLog) mLog->error("数据文件异常大（" + std::to_string(fileSize) + " 字节），拒绝加载：" + mPath.string());
        return core::Status{core::ErrorCode::PersistFailed};
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();

    // allow_exceptions=false：坏 JSON 返回 discarded，绝不抛异常（构建已关异常）。
    auto data = json::parse(buffer.str(), nullptr, false);
    if (data.is_discarded() || !data.is_object()) {
        if (mLog) mLog->error("数据文件损坏，已按空数据启动：" + mPath.string());
        return core::Status{core::ErrorCode::PersistFailed};
    }

    auto const& actors = data.contains("actors") ? data["actors"] : json::array();
    if (!actors.is_array()) {
        if (mLog) mLog->error("actors 字段不是数组，忽略");
        return core::Status{core::ErrorCode::PersistFailed};
    }

    for (auto const& item : actors) {
        if (!item.is_object()) continue;
        core::ActorRecord record;
        record.name      = item.value("name", std::string{});
        record.owner     = item.value("owner", std::string{});
        record.dimension = item.value("dimension", 0);
        record.pos.x     = item.value("x", 0.0F);
        record.pos.y     = item.value("y", 0.0F);
        record.pos.z     = item.value("z", 0.0F);
        record.createdAt = item.value("createdAt", 0LL);
        if (record.name.empty()) continue;
        out.push_back(std::move(record));
    }
    return core::Status{};
}

core::Status JsonActorStore::save(std::vector<core::ActorRecord> const& records) {
    json data;
    data["schema"] = kSchemaVersion;
    data["actors"] = json::array();
    for (auto const& record : records) {
        json item;
        item["name"]      = record.name;
        item["owner"]     = record.owner;
        item["dimension"] = record.dimension;
        item["x"]         = record.pos.x;
        item["y"]         = record.pos.y;
        item["z"]         = record.pos.z;
        item["createdAt"] = record.createdAt;
        data["actors"].push_back(std::move(item));
    }

    std::error_code ec;
    std::filesystem::create_directories(mPath.parent_path(), ec);

    const auto tmp = mPath.string() + ".tmp";
    {
        std::ofstream file(tmp, std::ios::binary | std::ios::trunc);
        if (!file) {
            if (mLog) mLog->error("无法写入 " + tmp);
            return core::Status{core::ErrorCode::PersistFailed};
        }
        file << data.dump(2);
        file.flush();
        if (!file) {
            if (mLog) mLog->error("写入 " + tmp + " 失败");
            return core::Status{core::ErrorCode::PersistFailed};
        }
    }

    // Windows 上 rename 不能覆盖已存在文件，但"先删再改名"会在两步之间留一个空窗：
    // 改成 旧→.bak、tmp→正式、再删 .bak，任何一步崩掉都还能从 .bak 捞回来。
    const auto backup = mPath.string() + ".bak";
    std::filesystem::remove(backup, ec);
    ec.clear();
    if (std::filesystem::exists(mPath)) {
        std::filesystem::rename(mPath, backup, ec);
        if (ec) {
            if (mLog) mLog->error("备份旧存档失败：" + ec.message());
            return core::Status{core::ErrorCode::PersistFailed};
        }
    }
    std::filesystem::rename(tmp, mPath, ec);
    if (ec) {
        if (mLog) mLog->error("替换 " + mPath.string() + " 失败：" + ec.message());
        return core::Status{core::ErrorCode::PersistFailed};
    }
    std::filesystem::remove(backup, ec);
    return core::Status{};
}

} // namespace fakeactor::infra
