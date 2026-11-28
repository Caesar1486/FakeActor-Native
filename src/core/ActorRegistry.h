
Enter file contents here
#pragma once

#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "core/Result.h"
#include "core/Types.h"

namespace fakeactor::core {

// 内存注册表：进程内唯一真相。落盘由 infra 负责，这里不碰文件系统，才能在离线单测里跑。
class ActorRegistry {
public:
    // 不重复做名称合法性判断，调用方（domain）已按顺序判过；这里只做去重与容量保护。
    [[nodiscard]] Status add(ActorRecord const& record);
    [[nodiscard]] bool   remove(std::string_view name);
    [[nodiscard]] ActorRecord const* find(std::string_view name) const;
    [[nodiscard]] int    countByOwner(std::string_view owner) const;
    [[nodiscard]] int    size() const noexcept;
    [[nodiscard]] std::vector<ActorRecord> list() const; // key 升序，输出稳定
    void clear() noexcept;

private:
    std::map<std::string, ActorRecord> mRecords;
};

} // namespace fakeactor::core
