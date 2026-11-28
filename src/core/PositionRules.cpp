
Enter file contents here
#include "core/PositionRules.h"

#include <algorithm>
#include <cmath>

namespace fakeactor::core {

Expected<Vec3f> clampPosition(Vec3f input) noexcept {
    if (!std::isfinite(input.x) || !std::isfinite(input.y) || !std::isfinite(input.z)) {
        return Expected<Vec3f>{.value = {}, .code = ErrorCode::InvalidPosition};
    }
    Vec3f out;
    out.x = std::clamp(input.x, -kMaxHorizontal, kMaxHorizontal);
    out.z = std::clamp(input.z, -kMaxHorizontal, kMaxHorizontal);
    out.y = std::clamp(input.y, kMinY, kMaxY);
    return Expected<Vec3f>{.value = out, .code = ErrorCode::Ok};
}

} // namespace fakeactor::core
