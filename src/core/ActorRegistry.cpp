
Enter file contents here
#include "core/ActorRegistry.h"

#include "core/NameRules.h"

namespace fakeactor::core {

Status ActorRegistry::add(ActorRecord const& record) {
    const std::string key = keyOf(record.name);
    if (key.empty()) {
        return Status{ErrorCode::InvalidName};
    }
    if (mRecords.contains(key)) {
        return Status{ErrorCode::NameTaken};
    }
    mRecords.emplace(key, record);
    return Status{};
}

bool ActorRegistry::remove(std::string_view name) {
    return mRecords.erase(keyOf(name)) > 0;
}

ActorRecord const* ActorRegistry::find(std::string_view name) const {
    auto it = mRecords.find(keyOf(name));
    return it == mRecords.end() ? nullptr : &it->second;
}

int ActorRegistry::countByOwner(std::string_view owner) const {
    const std::string key = keyOf(owner);
    int               count{};
    for (auto const& [_, record] : mRecords) {
        if (keyOf(record.owner) == key) {
            ++count;
        }
    }
    return count;
}

int ActorRegistry::size() const noexcept { return static_cast<int>(mRecords.size()); }

std::vector<ActorRecord> ActorRegistry::list() const {
    std::vector<ActorRecord> records;
    records.reserve(mRecords.size());
    for (auto const& [_, record] : mRecords) {
        records.push_back(record);
    }
    return records;
}

void ActorRegistry::clear() noexcept { mRecords.clear(); }

} // namespace fakeactor::core
