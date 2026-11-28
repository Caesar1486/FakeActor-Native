
Enter file contents here
#pragma once

#include "core/Result.h"
#include "core/Types.h"

namespace fakeactor::core {

// BDS 世界边界：水平 ±30,000,000（原版硬限制），高度 -64..320（含 1.18 之后的新维度范围）。
// 越界生成实体在世界序列化时会写坏区块，必须在进 API 之前掐掉。
inline constexpr float kMaxHorizontal = 30000000.0F;
inline constexpr float kMinY          = -64.0F;
inline constexpr float kMaxY          = 320.0F;

// NaN/Inf 直接判 InvalidPosition；其余夹到边界内。
[[nodiscard]] Expected<Vec3f> clampPosition(Vec3f input) noexcept;

} // namespace fakeactor::core
