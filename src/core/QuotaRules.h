
Enter file contents here
#pragma once

#include "core/Result.h"

namespace fakeactor::core {

struct QuotaLimits {
    int maxPerOwner{2};
    int maxTotal{16};
};

// 先判全局再判个人：全局满了时回“全局上限”比回“你的配额满了”更能说明真实原因。
[[nodiscard]] Status checkQuota(int ownerCount, int totalCount, QuotaLimits const& limits) noexcept;

} // namespace fakeactor::core
