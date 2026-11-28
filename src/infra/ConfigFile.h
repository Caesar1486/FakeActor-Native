
Enter file contents here
#pragma once

#include <filesystem>

#include "core/ConfigRules.h"
#include "infra/Log.h"

namespace fakeactor::infra {

// config/config.json 的读写。
// 不用 ll::config::loadConfig：它的 ParseType 走 nlohmann 的 allow_exceptions=true，
// 本工程 set_exceptions("none")，坏配置会直接把服带走。这里自己做安全解析 + 逐字段回退。
class ConfigFile {
public:
    ConfigFile(std::filesystem::path path, Log* log) : mPath(std::move(path)), mLog(log) {}

    // 缺字段/类型不对/越界 → 回退默认并记 warning；返回值已归一化（可直接喂 domain）。
    core::NormalizedConfig load();
    void                   save(core::CoreConfig const& config);

private:
    std::filesystem::path mPath;
    Log*                  mLog;
};

} // namespace fakeactor::infra
