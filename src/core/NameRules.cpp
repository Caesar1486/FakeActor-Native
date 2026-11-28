#include "core/NameRules.h"

#include <algorithm>
#include <cctype>

namespace fakeactor::core {

std::string keyOf(std::string_view name) {
    std::string key;
    key.reserve(name.size());
    for (char c : name) {
        key.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    return key;
}

namespace {

constexpr bool isNameChar(char c) noexcept {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

} // namespace

Status validateName(std::string_view name, NamePolicy const& policy) noexcept {
    const int length = static_cast<int>(name.size());
    if (length < policy.minLength || length > policy.maxLength) {
        return Status{ErrorCode::InvalidName};
    }
    // Bedrock 玩家名必须以字母开头，数字/下划线开头的名字 create 会直接失败。
    if (name.empty() || !((name[0] >= 'a' && name[0] <= 'z') || (name[0] >= 'A' && name[0] <= 'Z'))) {
        return Status{ErrorCode::InvalidName};
    }
    for (char c : name) {
        if (!isNameChar(c)) {
            return Status{ErrorCode::InvalidName};
        }
    }
    const std::string key = keyOf(name);
    if (std::find(policy.reserved.begin(), policy.reserved.end(), key) != policy.reserved.end()) {
        return Status{ErrorCode::InvalidName};
    }
    return Status{};
}

} // namespace fakeactor::core
