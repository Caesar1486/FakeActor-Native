
Enter file contents here
#include "infra/LangStore.h"

#include <fstream>

#include <nlohmann/json.hpp>

namespace fakeactor::infra {

namespace {

using nlohmann::json;

// 内置兜底文案：与 resources/lang/*.json 保持一致，改一处要同步另一处（CI 里有比对脚本）。
char const* const kBuiltinZh = R"({
  "mod.enabled": "FakeActor 已启用：上限 {0} 个/人，全服 {1} 个",
  "mod.disabled": "FakeActor 已停用",
  "help.title": "FakeActor 指令：",
  "help.line1": "/fakeactor status —— 查看状态与计数",
  "help.line2": "/fakeactor list —— 列出全部假人",
  "help.line3": "/fakeactor add <名字> <x> <y> <z> —— 生成假人",
  "help.line4": "/fakeactor remove <名字> —— 删除假人",
  "status.body": "启用={0} 总数={1}/{2} 存活={3} 每人上限={4}",
  "list.header": "假人列表（{0} 条）：",
  "list.item": "- {0}（拥有者 {1}，维度 {2}，坐标 {3},{4},{5}）",
  "list.empty": "当前没有假人。",
  "add.ok": "已生成假人 {0} 于 {1},{2},{3}",
  "remove.ok": "已删除假人 {0}",
  "event.join": "玩家 {0} 进入服务器，当前假人 {1} 个",
  "err.invalid_name": "名字不合法：3-16 位，只允许字母/数字/下划线，且不能是保留名",
  "err.name_taken": "这个名字的假人已经存在",
  "err.owner_quota": "你创建的假人已达个人上限",
  "err.global_quota": "全服假人已达上限",
  "err.not_found": "找不到这个假人",
  "err.spawn_failed": "假人生成失败，详见控制台日志",
  "err.persist_failed": "数据写入失败，本次操作已回滚",
  "err.disabled": "FakeActor 当前在配置里被禁用",
  "err.invalid_position": "坐标不合法（NaN/Inf 或超出世界边界）",
  "err.unknown": "操作失败：{0}"
})";

char const* const kBuiltinEn = R"({
  "mod.enabled": "FakeActor enabled: {0} per owner, {1} total",
  "mod.disabled": "FakeActor disabled",
  "help.title": "FakeActor commands:",
  "help.line1": "/fakeactor status - show state and counters",
  "help.line2": "/fakeactor list - list all fake players",
  "help.line3": "/fakeactor add <name> <x> <y> <z> - spawn a fake player",
  "help.line4": "/fakeactor remove <name> - remove a fake player",
  "status.body": "enabled={0} total={1}/{2} alive={3} perOwner={4}",
  "list.header": "Fake players ({0}):",
  "list.item": "- {0} (owner {1}, dim {2}, pos {3},{4},{5})",
  "list.empty": "No fake players.",
  "add.ok": "Spawned {0} at {1},{2},{3}",
  "remove.ok": "Removed {0}",
  "event.join": "Player {0} joined, {1} fake player(s) online",
  "err.invalid_name": "Invalid name: 3-16 chars, letters/digits/underscore only, not reserved",
  "err.name_taken": "A fake player with that name already exists",
  "err.owner_quota": "You reached your personal quota",
  "err.global_quota": "Global fake player quota reached",
  "err.not_found": "Fake player not found",
  "err.spawn_failed": "Spawn failed, see console log",
  "err.persist_failed": "Failed to save data, operation rolled back",
  "err.disabled": "FakeActor is disabled in config",
  "err.invalid_position": "Invalid position (NaN/Inf or out of world bounds)",
  "err.unknown": "Operation failed: {0}"
})";

void writeIfMissing(std::filesystem::path const& path, char const* content) {
    if (std::filesystem::exists(path)) {
        return;
    }
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file) {
        file << content;
    }
}

} // namespace

void LangStore::ensureFiles() {
    writeIfMissing(mLangDir / "zh_CN.json", kBuiltinZh);
    writeIfMissing(mLangDir / "en_US.json", kBuiltinEn);
    loadInto("zh_CN.json", mZh);
    loadInto("en_US.json", mEn);
}

void LangStore::loadInto(std::string const& file, std::unordered_map<std::string, std::string>& table) {
    const auto path = mLangDir / file;
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        if (mLog) mLog->warn("缺少语言文件，使用内置文案：" + path.string());
        return;
    }
    std::string content((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
    auto        data = json::parse(content, nullptr, false);
    if (data.is_discarded() || !data.is_object()) {
        if (mLog) mLog->error("语言文件不是合法 JSON，使用内置文案：" + path.string());
        return;
    }
    for (auto const& [key, value] : data.items()) {
        if (value.is_string()) {
            table[key] = value.get<std::string>();
        }
    }
}

std::string LangStore::text(std::string_view key, std::vector<std::string> const& args) const {
    std::string pattern;
    if (auto it = mZh.find(std::string{key}); it != mZh.end()) {
        pattern = it->second;
    } else if (auto it = mEn.find(std::string{key}); it != mEn.end()) {
        pattern = it->second;
    } else {
        return std::string{key};
    }

    for (size_t i = 0; i < args.size(); ++i) {
        const std::string token = "{" + std::to_string(i) + "}";
        size_t            pos{};
        while ((pos = pattern.find(token, pos)) != std::string::npos) {
            pattern.replace(pos, token.size(), args[i]);
            pos += args[i].size();
        }
    }
    return pattern;
}

} // namespace fakeactor::infra
