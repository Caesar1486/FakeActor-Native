
Enter file contents here
#pragma once

#include "domain/FakeActorService.h"
#include "infra/LangStore.h"
#include "infra/Log.h"

namespace fakeactor::entry {

// 命令入口：只负责解析参数、调 domain、把错误码翻成文案。
// 不在回调里做文件 IO 以外的重活，也不在这里碰实体 API。
class CommandEntry {
public:
    CommandEntry(domain::FakeActorService& service, infra::LangStore& lang, infra::Log& log)
    : mService(service), mLang(lang), mLog(log) {}

    bool registerCommand();

private:
    domain::FakeActorService& mService;
    infra::LangStore&         mLang;
    infra::Log&               mLog;
    bool                      mRegistered{false};
};

} // namespace fakeactor::entry
