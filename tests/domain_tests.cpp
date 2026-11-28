
Enter file contents here
// domain 层离线单测：用内存替身实现两个端口，验证“先落盘再生成”“失败回滚”“配额顺序”。
#include <cstdio>
#include <memory>
#include <string_view>
#include <string>
#include <vector>

#include "core/ConfigRules.h"
#include "domain/FakeActorService.h"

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

using namespace fakeactor;

class MemoryStore final : public domain::IActorStore {
public:
    std::vector<core::ActorRecord> records;
    int                            saves{};
    bool                           failSave{false};

    core::Status load(std::vector<core::ActorRecord>& out) override {
        out = records;
        return core::Status{};
    }
    core::Status save(std::vector<core::ActorRecord> const& input) override {
        ++saves;
        if (failSave) {
            return core::Status{core::ErrorCode::PersistFailed};
        }
        records = input;
        return core::Status{};
    }
};

class MemoryGateway final : public domain::IEntityGateway {
public:
    std::vector<std::string> alive;
    bool                     failSpawn{false};

    bool isAlive(std::string_view name) const override {
        for (auto const& item : alive) {
            if (item == name) return true;
        }
        return false;
    }
    core::Status spawn(core::ActorRecord const& record) override {
        if (failSpawn) {
            return core::Status{core::ErrorCode::SpawnFailed};
        }
        alive.push_back(record.name);
        return core::Status{};
    }
    core::Status despawn(std::string_view name) override {
        for (auto it = alive.begin(); it != alive.end(); ++it) {
            if (*it == name) {
                alive.erase(it);
                break;
            }
        }
        return core::Status{};
    }
};

struct Rig {
    MemoryStore                          store;
    MemoryGateway                        gateway;
    std::unique_ptr<domain::FakeActorService> service;

    explicit Rig(core::CoreConfig config = {}) {
        service = std::make_unique<domain::FakeActorService>(core::normalize(config), store, gateway);
    }
};

void testAddAndPersist() {
    Rig rig;
    auto status = rig.service->add("Alice", "Fake_One", core::Vec3f{10.0F, 64.0F, 10.0F}, 0);
    check(status.ok(), "正常添加");
    check(rig.store.records.size() == 1, "添加后已落盘");
    check(rig.gateway.isAlive("Fake_One"), "实体已生成");
    check(rig.service->add("Alice", "fake_one", core::Vec3f{}, 0).code == core::ErrorCode::NameTaken,
          "重名被拦");
}

void testSpawnFailureRollback() {
    Rig rig;
    rig.gateway.failSpawn = true;
    auto status = rig.service->add("Bob", "Ghost_One", core::Vec3f{}, 0);
    check(status.code == core::ErrorCode::SpawnFailed, "生成失败上报");
    check(rig.service->list().empty(), "内存已回滚");
    check(rig.store.records.empty(), "磁盘已回滚（不会重启后凭空多一条）");
}

void testPersistFailureRollback() {
    Rig rig;
    rig.store.saves = 0;
    auto status = rig.service->add("Carol", "Fake_Two", core::Vec3f{}, 0);
    check(status.ok() && rig.store.records.size() == 1, "先落盘成功");

    rig.store.failSave = true;
    auto failed = rig.service->add("Carol", "Fake_Three", core::Vec3f{50000000.0F, 400.0F, 0.0F}, 0);
    check(failed.code == core::ErrorCode::PersistFailed, "写盘失败上报");
    check(rig.service->list().size() == 1, "写盘失败后内存回滚");
}

void testQuotaOrder() {
    core::CoreConfig config;
    config.maxActorsPerOwner = 2;
    config.maxActorsTotal    = 3;
    Rig rig{config};
    check(rig.service->add("Dave", "Fake_A", core::Vec3f{}, 0).ok(), "第 1 个");
    check(rig.service->add("Dave", "Fake_B", core::Vec3f{}, 0).ok(), "第 2 个");
    check(rig.service->add("Dave", "Fake_C", core::Vec3f{}, 0).code == core::ErrorCode::OwnerQuotaExceeded,
          "个人配额拦");
    check(rig.service->add("Eve", "Fake_D", core::Vec3f{}, 0).ok(), "别人还能建");
    check(rig.service->add("Eve", "Fake_E", core::Vec3f{}, 0).code == core::ErrorCode::GlobalQuotaExceeded,
          "全局上限优先报");
}

void testRemoveAndReconcile() {
    Rig rig;
    check(rig.service->add("Frank", "Fake_X", core::Vec3f{}, 0).ok(), "先建");
    check(rig.service->remove("fake_x").ok(), "删除大小写不敏感");
    check(rig.service->list().empty(), "删除后列表为空");
    check(rig.service->remove("Fake_X").code == core::ErrorCode::NotFound, "重复删除报 NotFound");

    // 模拟重启：磁盘有记录但实体没了
    core::ActorRecord record;
    record.name  = "Fake_Y";
    record.owner = "Frank";
    rig.store.records.push_back(record);
    auto rebuilt = std::make_unique<domain::FakeActorService>(core::normalize(core::CoreConfig{}), rig.store, rig.gateway);
    check(rebuilt->initialize().ok(), "初始化成功");
    check(rig.gateway.isAlive("Fake_Y"), "缺失假人被补回");
}

void testDisabled() {
    core::CoreConfig config;
    config.enabled = false;
    Rig rig{config};
    check(rig.service->add("Grace", "Fake_Z", core::Vec3f{}, 0).code == core::ErrorCode::Disabled,
          "禁用时拒绝添加");
}

} // namespace

int main() {
    testAddAndPersist();
    testSpawnFailureRollback();
    testPersistFailureRollback();
    testQuotaOrder();
    testRemoveAndReconcile();
    testDisabled();
    std::printf("%d checks, %d failures\n", gChecks, gFailures);
    return gFailures == 0 ? 0 : 1;
}
