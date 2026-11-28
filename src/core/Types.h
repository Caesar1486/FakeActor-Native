
Enter file contents here
#pragma once

#include <string>

namespace fakeactor::core {

// 坐标统一用 float：BDS 世界坐标是 float，跨 ABI 传 double 会引入无谓的精度假设。
struct Vec3f {
    float x{};
    float y{};
    float z{};
};

// 一条假人记录。name 保留创建者输入的大小写用于展示，查找用 NameRules::keyOf() 归一化。
struct ActorRecord {
    std::string name;
    std::string owner;
    int         dimension{};
    Vec3f       pos;
    long long   createdAt{}; // Unix 秒，仅用于审计与排序
};

} // namespace fakeactor::core
