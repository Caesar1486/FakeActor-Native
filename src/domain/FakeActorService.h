#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "core/ActorRegistry.h"
#include "core/ConfigRules.h"
#include "core/Result.h"
#include "core/Types.h"
#include "domain/Ports.h"

namespace fakeactor::domain {

struct ServiceSnapshot {
    bool enabled{};
    int  total{};
    int  alive{};
    int  maxPerOwner{};
    int  maxTotal{};
};

class FakeActorService {
public:
    FakeActorService(core::NormalizedConfig config, IActorStore& store, IEntityGateway& gateway);

    // 读盘 → 注册表 → 用真实实体校准（缺的补、多的留待人工处理）→ 回写一次。
    core::Status initialize();

    // 热重载只换规则，不动实体；正在跑的假人不受影响。
    void reload(core::NormalizedConfig config);

    core::Status add(std::string_view owner, std::string_view name, core::Vec3f pos, int dimension);

    // 复活缺失的假人。玩家进服或定时器调用，budget 限制单次最多补几个，避免一进服就卡主线程。
    // 只断开实体，不动注册表：用于关服/停用时的清理，记录要留给下次启动复活。
    int despawnAll();

    int reconcile(int budget);
    core::Status remove(std::string_view name);

    [[nodiscard]] std::vector<core::ActorRecord> list() const;
    [[nodiscard]] ServiceSnapshot               snapshot() const;
    [[nodiscard]] core::NamePolicy              namePolicy() const;
    [[nodiscard]] core::QuotaLimits             quota() const;
    [[nodiscard]] bool                          enabled() const;

private:
    core::Status persist();

    core::NormalizedConfig  mConfig;
    core::NamePolicy        mNamePolicy;
    core::QuotaLimits       mQuota;
    core::ActorRegistry     mRegistry;
    IActorStore&            mStore;
    IEntityGateway&         mGateway;
};

} // namespace fakeactor::domain
