// core 离线单测：只用 g++ -std=c++20 就能跑，不依赖 LL / BDS。
// 覆盖：名称规则、配额、坐标钳制、注册表去重、配置归一化回退。
#include <algorithm>
#include <cstdio>
#include <limits>
#include <string>

#include "core/ActorRegistry.h"
#include "core/ConfigRules.h"
#include "core/NameRules.h"
#include "core/PositionRules.h"
#include "core/QuotaRules.h"

namespace {

int gFailures = 0;
int gChecks   = 0;

void check(bool condition, char const* name) {
    ++gChecks;
    if (!condition) {
        ++gFailures;
        std::printf("[FAIL] %s\n", name);
    }
}

using namespace fakeactor::core;

NamePolicy defaultPolicy() {
    NamePolicy policy;
    policy.reserved = {"admin", "console", "server"};
    return policy;
}

ActorRecord makeRecord(const char* name, const char* owner) {
    ActorRecord record;
    record.name  = name;
    record.owner = owner;
    record.pos   = Vec3f{1.0F, 64.0F, 2.0F};
    return record;
}

void testNames() {
    check(validateName("Steve_01", defaultPolicy()).ok(), "合法名通过");
    check(validateName("ab", defaultPolicy()).code == ErrorCode::InvalidName, "长度不足拒绝");
    check(validateName("1Bot", defaultPolicy()).code == ErrorCode::InvalidName, "数字开头拒绝");
    check(validateName("_bot", defaultPolicy()).code == ErrorCode::InvalidName, "下划线开头拒绝");
    check(validateName("this_name_is_way_too_long", defaultPolicy()).code == ErrorCode::InvalidName,
          "超长拒绝");
    check(validateName("bad name", defaultPolicy()).code == ErrorCode::InvalidName, "空格拒绝");
    check(validateName("bad-name", defaultPolicy()).code == ErrorCode::InvalidName, "连字符拒绝");
    check(validateName("ADMIN", defaultPolicy()).code == ErrorCode::InvalidName,
          "保留名大小写不敏感");
    check(keyOf("StEve") == "steve", "key 小写化");
}

void testQuota() {
    QuotaLimits limits{2, 10};
    check(checkQuota(0, 0, limits).ok(), "空配额可建");
    check(checkQuota(2, 3, limits).code == ErrorCode::OwnerQuotaExceeded, "个人配额拦");
    check(checkQuota(0, 10, limits).code == ErrorCode::GlobalQuotaExceeded, "全局配额先判");
    check(checkQuota(2, 10, limits).code == ErrorCode::GlobalQuotaExceeded, "同时满时回全局");
}

void testClamp() {
    auto inside = clampPosition(Vec3f{100.0F, 70.0F, -200.0F});
    check(inside.ok() && inside.value.x == 100.0F && inside.value.y == 70.0F, "界内不变");

    auto high = clampPosition(Vec3f{40000000.0F, 900.0F, -40000000.0F});
    check(high.ok() && high.value.x == kMaxHorizontal && high.value.z == -kMaxHorizontal &&
              high.value.y == kMaxY,
          "越界钳制");

    auto low = clampPosition(Vec3f{0.0F, -300.0F, 0.0F});
    check(low.ok() && low.value.y == kMinY, "低于下限钳制");

    auto nan = clampPosition(Vec3f{0.0F, std::numeric_limits<float>::quiet_NaN(), 0.0F});
    check(nan.code == ErrorCode::InvalidPosition, "NaN 拒绝");
}

void testRegistry() {
    ActorRegistry registry;
    check(registry.add(makeRecord("Fake_One", "Alice")).ok(), "首次加入");
    check(registry.add(makeRecord("fake_one", "Alice")).code == ErrorCode::NameTaken,
          "大小写重名被拦");
    check(registry.add(makeRecord("", "Alice")).code == ErrorCode::InvalidName, "空名拒绝");
    check(registry.size() == 1, "只有一条");
    check(registry.countByOwner("ALICE") == 1, "拥有者统计大小写不敏感");

    (void)registry.add(makeRecord("Fake_Two", "Bob"));
    auto listed = registry.list();
    check(listed.size() == 2 && listed[0].name == "Fake_One", "list 按 key 升序稳定");

    check(registry.remove("FAKE_TWO"), "删除大小写不敏感");
    check(!registry.remove("Fake_Two"), "重复删除返回 false");
    check(registry.find("fake_one") != nullptr, "find 命中");
    registry.clear();
    check(registry.size() == 0, "clear 生效");
}

void testConfig() {
    NormalizedConfig good = normalize(CoreConfig{});
    check(good.warnings.empty(), "默认配置无告警");
    check(good.config.maxActorsPerOwner == 2, "默认配额");
    check(makeNamePolicy(good).reserved.size() == 3, "默认保留名三条");

    CoreConfig bad;
    bad.maxActorsPerOwner = 0;   // 事故值
    bad.maxActorsTotal    = 999; // 越界
    bad.maxNameLength     = 2;   // 越界
    bad.reservedNames     = " Admin , ,Console ";
    NormalizedConfig fixed = normalize(bad);
    check(fixed.config.maxActorsPerOwner == 2 && fixed.config.maxActorsTotal == 256 &&
              fixed.config.maxNameLength == 3,
          "越界值回退/钳制");
    check(fixed.warnings.size() == 3, "每个坏值各一条告警");

    auto policy = makeNamePolicy(fixed);
    check(std::find(policy.reserved.begin(), policy.reserved.end(), "admin") != policy.reserved.end(),
          "保留名去空格并归一化");
}

} // namespace

int main() {
    testNames();
    testQuota();
    testClamp();
    testRegistry();
    testConfig();
    std::printf("%d checks, %d failures\n", gChecks, gFailures);
    return gFailures == 0 ? 0 : 1;
}
