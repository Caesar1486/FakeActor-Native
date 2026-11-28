#include "domain/FakeActorService.h"

#include "core/PositionRules.h"

#include <utility>

namespace fakeactor::domain {

FakeActorService::FakeActorService(core::NormalizedConfig config, IActorStore& store, IEntityGateway& gateway)
: mConfig(std::move(config)),
  mNamePolicy(core::makeNamePolicy(mConfig)),
  mQuota(core::makeQuotaLimits(mConfig)),
  mStore(store),
  mGateway(gateway) {}

core::Status FakeActorService::initialize() {
    std::vector<core::ActorRecord> records;
    auto                           status = mStore.load(records);
    if (!status.ok()) {
        return status;
    }

    mRegistry.clear();
    for (auto const& record : records) {
        // 磁盘里出现重名只可能是历史坏数据，保留先读到的那条，其余丢弃并靠回写修正。
        (void)mRegistry.add(record);
    }

    for (auto const& record : mRegistry.list()) {
        if (mGateway.isAlive(record.name)) {
            continue;
        }
        if (mConfig.config.respawnOnLoad) {
            (void)mGateway.spawn(record); // 单条失败不影响其它假人，状态里 alive 会体现
        }
    }

    return persist();
}

void FakeActorService::reload(core::NormalizedConfig config) {
    mConfig     = std::move(config);
    mNamePolicy = core::makeNamePolicy(mConfig);
    mQuota      = core::makeQuotaLimits(mConfig);
}

core::Status FakeActorService::add(std::string_view owner, std::string_view name, core::Vec3f pos, int dimension) {
    if (!mConfig.config.enabled) {
        return core::Status{core::ErrorCode::Disabled};
    }
    if (auto status = core::validateName(name, mNamePolicy); !status.ok()) {
        return status;
    }

    const int ownerCount = mRegistry.countByOwner(owner);
    if (auto status = core::checkQuota(ownerCount, mRegistry.size(), mQuota); !status.ok()) {
        return status;
    }

    auto clamped = core::clampPosition(pos);
    if (!clamped.ok()) {
        return core::Status{clamped.code};
    }

    core::ActorRecord record;
    record.name      = std::string{name};
    record.owner     = std::string{owner};
    record.dimension = dimension;
    record.pos       = clamped.value;

    if (auto status = mRegistry.add(record); !status.ok()) {
        return status;
    }

    // 先落盘再生成：生成失败要回滚内存，不能让重启后凭空多出一条记录。
    if (auto status = persist(); !status.ok()) {
        (void)mRegistry.remove(name);
        return status;
    }

    if (auto status = mGateway.spawn(record); !status.ok()) {
        (void)mRegistry.remove(name);
        (void)persist();
        return core::Status{core::ErrorCode::SpawnFailed};
    }
    return core::Status{};
}

core::Status FakeActorService::remove(std::string_view name) {
    if (mRegistry.find(name) == nullptr) {
        return core::Status{core::ErrorCode::NotFound};
    }
    // 实体可能已经因为崩服/手动清理而消失，despawn 失败不算删除失败；
    // 注册表必须摘掉，否则重启后又被“复活”回来。
    (void)mGateway.despawn(name);
    (void)mRegistry.remove(name);
    return persist();
}

int FakeActorService::despawnAll() {
    int removed{};
    for (auto const& record : mRegistry.list()) {
        if (!mGateway.isAlive(record.name)) {
            continue;
        }
        if (mGateway.despawn(record.name).ok()) {
            ++removed;
        }
    }
    return removed;
}

int FakeActorService::reconcile(int budget) {
    if (budget <= 0) {
        return 0;
    }
    int revived{};
    for (auto const& record : mRegistry.list()) {
        if (revived >= budget) {
            break;
        }
        if (mGateway.isAlive(record.name)) {
            continue;
        }
        if (mGateway.spawn(record).ok()) {
            ++revived;
        }
    }
    return revived;
}

std::vector<core::ActorRecord> FakeActorService::list() const { return mRegistry.list(); }

ServiceSnapshot FakeActorService::snapshot() const {
    ServiceSnapshot snap;
    snap.enabled     = mConfig.config.enabled;
    snap.total       = mRegistry.size();
    snap.maxPerOwner = mQuota.maxPerOwner;
    snap.maxTotal    = mQuota.maxTotal;
    for (auto const& record : mRegistry.list()) {
        if (mGateway.isAlive(record.name)) {
            ++snap.alive;
        }
    }
    return snap;
}

core::NamePolicy  FakeActorService::namePolicy() const { return mNamePolicy; }
core::QuotaLimits FakeActorService::quota() const { return mQuota; }
bool              FakeActorService::enabled() const { return mConfig.config.enabled; }

core::Status FakeActorService::persist() { return mStore.save(mRegistry.list()); }

} // namespace fakeactor::domain
