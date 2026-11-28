
Enter file contents here
#pragma once

#include "ll/api/event/EventBus.h"

#include "domain/FakeActorService.h"
#include "infra/LangStore.h"
#include "infra/Log.h"

namespace fakeactor::entry {

// 事件入口。阶段 1 只订 PlayerJoinEvent：证明订阅/注销链路可用，
// 同时借玩家进服的机会补一个缺失的假人（限流到每次进服最多 1 个）。
class EventEntry {
public:
    EventEntry(domain::FakeActorService& service, infra::LangStore& lang, infra::Log& log)
    : mService(service), mLang(lang), mLog(log) {}

    bool subscribe();
    void unsubscribe();

private:
    domain::FakeActorService& mService;
    infra::LangStore&         mLang;
    infra::Log&               mLog;
    ll::event::ListenerPtr    mJoinListener;
};

} // namespace fakeactor::entry
