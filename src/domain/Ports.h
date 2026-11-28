
Enter file contents here
#pragma once

#include <string_view>
#include <vector>

#include "core/Result.h"
#include "core/Types.h"

namespace fakeactor::domain {

// domain 只认这两个端口，LL 与文件系统都在 infra 后面。
// 这样 core+domain 能在没有 BDS 的机器上跑单测，也方便阶段 2 换持久化实现。
class IActorStore {
public:
    virtual ~IActorStore() = default;
    virtual core::Status load(std::vector<core::ActorRecord>& out) = 0;
    virtual core::Status save(std::vector<core::ActorRecord> const& records) = 0;
};

class IEntityGateway {
public:
    virtual ~IEntityGateway() = default;
    virtual bool         isAlive(std::string_view name) const = 0;
    virtual core::Status spawn(core::ActorRecord const& record) = 0;
    virtual core::Status despawn(std::string_view name) = 0;
};

} // namespace fakeactor::domain
