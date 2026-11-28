#include "infra/SimulatedPlayerGateway.h"

#include "ll/api/service/Bedrock.h"

#include "mc/server/SimulatedPlayer.h"
#include "mc/world/actor/player/Player.h"
#include "mc/world/level/Level.h"

namespace fakeactor::infra {

namespace {

// Level 在模组 enable 阶段已就绪；拿不到说明服务端还没起世界，直接失败而不是空指针。
Level* level() {
    auto ref = ll::service::getLevel();
    return ref ? &*ref : nullptr;
}

} // namespace

bool SimulatedPlayerGateway::isAlive(std::string_view name) const {
    Level* lvl = level();
    if (lvl == nullptr) {
        return false;
    }
    Player* player = lvl->getPlayer(std::string{name});
    return player != nullptr && player->isSimulatedPlayer();
}

core::Status SimulatedPlayerGateway::spawn(core::ActorRecord const& record) {
    Level* lvl = level();
    if (lvl == nullptr) {
        return core::Status{core::ErrorCode::SpawnFailed};
    }

    // SimulatedPlayer 是 BDS 自带的模拟玩家（假人）实现，不需要伪造 XUID 或改玩家列表。
    auto sim = SimulatedPlayer::create(
        record.name,
        Vec3{record.pos.x, record.pos.y, record.pos.z},
        static_cast<DimensionType>(record.dimension)
    );
    if (!sim) {
        return core::Status{core::ErrorCode::SpawnFailed};
    }
    return core::Status{};
}

core::Status SimulatedPlayerGateway::despawn(std::string_view name) {
    Level* lvl = level();
    if (lvl == nullptr) {
        return core::Status{core::ErrorCode::NotFound};
    }
    Player* player = lvl->getPlayer(std::string{name});
    if (player == nullptr || !player->isSimulatedPlayer()) {
        return core::Status{}; // 实体本来就不在，按成功处理（删除以注册表为准）
    }

    // 没有 RTTI，不能用 dynamic_cast；先用 isSimulatedPlayer() 确认类型，再取实体上下文换指针。
    auto* sim = SimulatedPlayer::tryGetFromEntity(player->getEntityContext(), false);
    if (sim == nullptr) {
        // isSimulatedPlayer() 已经判过类型，这里退一步直接转：宁可断开也不能留一个断不掉的孤儿假人。
        sim = static_cast<SimulatedPlayer*>(player);
    }
    sim->simulateDisconnect();
    return core::Status{};
}

} // namespace fakeactor::infra
