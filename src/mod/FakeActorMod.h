
Enter file contents here
#pragma once

#include <memory>

#include "ll/api/mod/NativeMod.h"

#include "domain/FakeActorService.h"
#include "entry/CommandEntry.h"
#include "entry/EventEntry.h"
#include "infra/ConfigFile.h"
#include "infra/JsonActorStore.h"
#include "infra/LangStore.h"
#include "infra/Log.h"
#include "infra/SimulatedPlayerGateway.h"

namespace fakeactor {

class FakeActorMod {
public:
    static FakeActorMod& getInstance();

    FakeActorMod();

    [[nodiscard]] ll::mod::NativeMod& getSelf() const { return mSelf; }

    bool load();
    bool enable();
    bool disable();

private:
    ll::mod::NativeMod& mSelf;

    std::unique_ptr<infra::Log>                   mLog;
    std::unique_ptr<infra::ConfigFile>            mConfigFile;
    std::unique_ptr<infra::LangStore>             mLang;
    std::unique_ptr<infra::JsonActorStore>        mStore;
    std::unique_ptr<infra::SimulatedPlayerGateway> mGateway;
    std::unique_ptr<domain::FakeActorService>     mService;
    std::unique_ptr<entry::CommandEntry>          mCommands;
    std::unique_ptr<entry::EventEntry>            mEvents;
};

} // namespace fakeactor
