
Enter file contents here
#include "core/ConfigRules.h"

#include <algorithm>
#include <cctype>

namespace fakeactor::core {

namespace {

std::string trim(std::string_view text) {
    size_t begin{};
    size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return std::string{text.substr(begin, end - begin)};
}

// 越界钳制到最近的边界而不是统一回默认：管理员把上限调成 999 时，意图是“加大”，
// 钳到 256 比打回默认更能保住意图。
int clampInt(int value, int low, int high, const char* key, std::vector<std::string>& warnings) {
    if (value < low) {
        warnings.emplace_back(std::string{key} + " 低于下限，已钳制到 " + std::to_string(low));
        return low;
    }
    if (value > high) {
        warnings.emplace_back(std::string{key} + " 高于上限，已钳制到 " + std::to_string(high));
        return high;
    }
    return value;
}

} // namespace

NormalizedConfig normalize(CoreConfig input) {
    NormalizedConfig out;
    out.config = input;

    // 每拥有者上限：0 会变成“谁都建不了”，那是配置事故，回退默认 2 并告警。
    if (input.maxActorsPerOwner <= 0 || input.maxActorsPerOwner > 32) {
        out.warnings.emplace_back("maxActorsPerOwner 需在 1..32，已回退 2");
        out.config.maxActorsPerOwner = 2;
    }
    out.config.maxActorsTotal = clampInt(input.maxActorsTotal, 1, 256, "maxActorsTotal", out.warnings);
    out.config.maxNameLength  = clampInt(input.maxNameLength, 3, 16, "maxNameLength", out.warnings);

    std::vector<std::string> reserved;
    std::string              current;
    auto                     flush = [&] {
        if (!current.empty()) {
            reserved.push_back(keyOf(trim(current)));
            current.clear();
        }
    };
    for (char c : input.reservedNames) {
        if (c == ',') {
            flush();
        } else {
            current.push_back(c);
        }
    }
    flush();

    std::sort(reserved.begin(), reserved.end());
    reserved.erase(std::unique(reserved.begin(), reserved.end()), reserved.end());
    if (std::find(reserved.begin(), reserved.end(), "console") == reserved.end()) {
        reserved.emplace_back("console"); // 控制台名永远不能当假人名，无论配置怎么写
    }
    out.config.reservedNames = std::string{};
    for (size_t i = 0; i < reserved.size(); ++i) {
        if (i != 0) {
            out.config.reservedNames.push_back(',');
        }
        out.config.reservedNames += reserved[i];
    }
    return out;
}

NamePolicy makeNamePolicy(NormalizedConfig const& normalized) {
    NamePolicy policy;
    policy.minLength = 3;
    policy.maxLength = normalized.config.maxNameLength;

    std::string current;
    auto        flush = [&] {
        if (!current.empty()) {
            policy.reserved.push_back(keyOf(current));
            current.clear();
        }
    };
    for (char c : normalized.config.reservedNames) {
        if (c == ',') {
            flush();
        } else {
            current.push_back(c);
        }
    }
    flush();
    return policy;
}

QuotaLimits makeQuotaLimits(NormalizedConfig const& normalized) {
    return QuotaLimits{normalized.config.maxActorsPerOwner, normalized.config.maxActorsTotal};
}

} // namespace fakeactor::core
