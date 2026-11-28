
Enter file contents here
#include "infra/JsonActorStore.h"

#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>

namespace fakeactor::infra {

namespace {

using nlohmann::json;

constexpr int kSchemaVersion = 1;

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

    // rename 覆盖原文件：Windows 上目标存在时 rename 会失败，先删再改名。
    std::filesystem::remove(mPath, ec);
    std::filesystem::rename(tmp, mPath, ec);
    if (ec) {
        if (mLog) mLog->error("替换 " + mPath.string() + " 失败：" + ec.message());
        return core::Status{core::ErrorCode::PersistFailed};
    }
    return core::Status{};
}

} // namespace fakeactor::infra
