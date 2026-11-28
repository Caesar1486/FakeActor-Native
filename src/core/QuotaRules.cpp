
Enter file contents here
#include "core/QuotaRules.h"

namespace fakeactor::core {

Status checkQuota(int ownerCount, int totalCount, QuotaLimits const& limits) noexcept {
    if (limits.maxTotal > 0 && totalCount >= limits.maxTotal) {
        return Status{ErrorCode::GlobalQuotaExceeded};
    }
    if (limits.maxPerOwner > 0 && ownerCount >= limits.maxPerOwner) {
        return Status{ErrorCode::OwnerQuotaExceeded};
    }
    return Status{};
}

} // namespace fakeactor::core
