
Enter file contents here
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "domain/Ports.h"
#include "infra/Log.h"

namespace fakeactor::infra {

// data/actors.json 持久化。写盘走 tmp + rename，进程被杀不会留下半个 JSON。
class JsonActorStore final : public domain::IActorStore {
public:
    JsonActorStore(std::filesystem::path path, Log* log) : mPath(std::move(path)), mLog(log) {}

    core::Status load(std::vector<core::ActorRecord>& out) override;
    core::Status save(std::vector<core::ActorRecord> const& records) override;

private:
    std::filesystem::path mPath;
    Log*                  mLog;
};

} // namespace fakeactor::infra
