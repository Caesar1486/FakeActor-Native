
Enter file contents here
#pragma once

#include "domain/Ports.h"

namespace fakeactor::infra {

// 唯一直接碰 BDS/LL 实体 API 的地方。阶段 1 只做“生成 / 移除 / 是否存活”，
// 行为循环（寻路、攻击）留在阶段 2，避免把未验证的 AI 调用混进来。
class SimulatedPlayerGateway final : public domain::IEntityGateway {
public:
    bool         isAlive(std::string_view name) const override;
    core::Status spawn(core::ActorRecord const& record) override;
    core::Status despawn(std::string_view name) override;
};

} // namespace fakeactor::infra
