#include "infra/ConfigFile.h"

#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>

namespace fakeactor::infra {

namespace {

using nlohmann::json;

constexpr int         kConfigVersion = 1;
constexpr std::size_t kMaxConfigBytes = 1U * 1024U * 1024U;

json toJson(core::CoreConfig const& config) {
    json data;
    data["_readme"] =
        "maxActorsPerOwner=每个玩家能建几个假人；maxActorsTotal=全服上限；maxNameLength=假人名长度上限"
        "（3-16）；reservedNames=保留名，逗号分隔；respawnOnLoad=启动时是否把缺的假人补回来";
    data["version"]          = kConfigVersion;
    data["enabled"]          = config.enabled;
    data["maxActorsPerOwner"] = config.maxActorsPerOwner;
    data["maxActorsTotal"]    = config.maxActorsTotal;
    data["maxNameLength"]     = config.maxNameLength;
    data["respawnOnLoad"]     = config.respawnOnLoad;
    data["reservedNames"]     = config.reservedNames;
    return data;
}

} // namespace

core::NormalizedConfig ConfigFile::load() {
    core::CoreConfig config;

    if (!std::filesystem::exists(mPath)) {
        save(config);
        if (mLog) mLog->info("首次启动，已生成默认配置：" + mPath.string());
        return core::normalize(config);
    }

    std::ifstream file(mPath, std::ios::binary);
    if (!file) {
        if (mLog) mLog->error("配置不可读，使用默认值：" + mPath.string());
        return core::normalize(config);
    }
    std::error_code sizeEc;
    auto const      fileSize = std::filesystem::file_size(mPath, sizeEc);
    if (!sizeEc && fileSize > kMaxConfigBytes) {
        if (mLog) mLog->error("配置文件异常大（" + std::to_string(fileSize) + " 字节），使用默认值");
        return core::normalize(config);
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();

    auto data = json::parse(buffer.str(), nullptr, false);
    if (data.is_discarded() || !data.is_object()) {
        if (mLog) mLog->error("配置不是合法 JSON，使用默认值（原文件保留）：" + mPath.string());
        return core::normalize(config);
    }

    auto readBool = [&](char const* key, bool fallback) {
        if (!data.contains(key) || !data[key].is_boolean()) {
            if (data.contains(key) && mLog) mLog->warn(std::string{key} + " 类型不对，已回退");
            return fallback;
        }
        return data[key].get<bool>();
    };
    auto readInt = [&](char const* key, int fallback) {
        if (!data.contains(key) || !data[key].is_number_integer()) {
            if (data.contains(key) && mLog) mLog->warn(std::string{key} + " 类型不对，已回退");
            return fallback;
        }
        return data[key].get<int>();
    };
    auto readString = [&](char const* key, std::string fallback) {
        if (!data.contains(key) || !data[key].is_string()) {
            if (data.contains(key) && mLog) mLog->warn(std::string{key} + " 类型不对，已回退");
            return fallback;
        }
        return data[key].get<std::string>();
    };

    config.enabled          = readBool("enabled", config.enabled);
    config.maxActorsPerOwner = readInt("maxActorsPerOwner", config.maxActorsPerOwner);
    config.maxActorsTotal    = readInt("maxActorsTotal", config.maxActorsTotal);
    config.maxNameLength     = readInt("maxNameLength", config.maxNameLength);
    config.respawnOnLoad     = readBool("respawnOnLoad", config.respawnOnLoad);
    config.reservedNames     = readString("reservedNames", config.reservedNames);

    auto normalized = core::normalize(config);
    for (auto const& warning : normalized.warnings) {
        if (mLog) mLog->warn(warning);
    }

    // 版本不同说明是旧结构，补全新字段后立刻回写，避免用户手里一直留着半旧文件。
    const int version = data.contains("version") && data["version"].is_number_integer()
                            ? data["version"].get<int>()
                            : 0;
    if (version != kConfigVersion) {
        save(normalized.config);
        if (mLog) mLog->info("配置版本 " + std::to_string(version) + " → " + std::to_string(kConfigVersion) +
                             "，已补全并回写");
    }
    return normalized;
}

void ConfigFile::save(core::CoreConfig const& config) {
    std::error_code ec;
    std::filesystem::create_directories(mPath.parent_path(), ec);
    std::ofstream file(mPath, std::ios::binary | std::ios::trunc);
    if (!file) {
        if (mLog) mLog->error("无法写入配置：" + mPath.string());
        return;
    }
    file << toJson(config).dump(2);
}

} // namespace fakeactor::infra
