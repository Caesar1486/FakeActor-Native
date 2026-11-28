
Enter file contents here
#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "infra/Log.h"

namespace fakeactor::infra {

// lang/zh_CN.json + lang/en_US.json。首次启动若文件缺失，用内置文案补写，
// 保证“拷进去就能用”，不依赖打包时是否把 lang 带全。
class LangStore {
public:
    LangStore(std::filesystem::path langDir, Log* log) : mLangDir(std::move(langDir)), mLog(log) {}

    void ensureFiles();

    // 取不到 key 时回退英文，再回退 key 本身：宁可显示 key，也不要因为缺一条文案崩。
    [[nodiscard]] std::string text(std::string_view key, std::vector<std::string> const& args = {}) const;

private:
    void loadInto(std::string const& file, std::unordered_map<std::string, std::string>& table);

    std::filesystem::path                       mLangDir;
    Log*                                        mLog;
    std::unordered_map<std::string, std::string> mZh;
    std::unordered_map<std::string, std::string> mEn;
};

} // namespace fakeactor::infra
