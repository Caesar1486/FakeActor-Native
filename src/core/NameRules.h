
Enter file contents here
#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "core/Result.h"

namespace fakeactor::core {

struct NamePolicy {
    int                      minLength{3};
    int                      maxLength{16};
    std::vector<std::string> reserved; // 已归一化为小写
};

// 假人名只允许 ASCII 字母/数字/下划线：BDS 的玩家名查询对非 ASCII 行为不一致，
// 且假人会被写进玩家列表，奇怪字符会导致后续 getPlayer() 查不到。
[[nodiscard]] Status validateName(std::string_view name, NamePolicy const& policy) noexcept;

// 查找键：小写化。BDS 玩家名本身大小写不敏感，假人必须跟这条走，否则大小写变体会重名。
[[nodiscard]] std::string keyOf(std::string_view name);

} // namespace fakeactor::core
