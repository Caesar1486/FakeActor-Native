
Enter file contents here
#pragma once

#include <string>
#include <vector>

#include "core/NameRules.h"
#include "core/QuotaRules.h"

namespace fakeactor::core {

// 与配置文件一一对应的扁平结构：不嵌套、不用数组，便于 ll::config 反射序列化与手改。
struct CoreConfig {
    bool        enabled{true};
    int         maxActorsPerOwner{2};
    int         maxActorsTotal{16};
    int         maxNameLength{16};
    bool        respawnOnLoad{true};
    std::string reservedNames{"admin,server,console"};
};

struct NormalizedConfig {
    CoreConfig               config;
    std::vector<std::string> warnings; // 人话告警，由 infra 写进日志；坏值回退默认而不是崩服
};

// 钳制所有数值项并把保留名归一化；越界值不拒绝启动，只回退 + 记一条 warning。
[[nodiscard]] NormalizedConfig normalize(CoreConfig input);

[[nodiscard]] NamePolicy  makeNamePolicy(NormalizedConfig const& normalized);
[[nodiscard]] QuotaLimits makeQuotaLimits(NormalizedConfig const& normalized);

} // namespace fakeactor::core
