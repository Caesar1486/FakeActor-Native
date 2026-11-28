#include "mod/FakeActorMod.h"

#include "ll/api/mod/RegisterHelper.h"
#include "ll/api/service/Bedrock.h"

namespace fakeactor {

namespace {

// LL 与 BDS 是绑定发布的二进制：26.60 线只对应 BDS 1.26.60。
// 真正的版本拦截在 lip 侧（lip.toml 的 deps 写 26.60.*），运行期这里只兜“环境未就绪”。
constexpr char const* kSupportedLlmLine = "26.60.x";
constexpr char const* kSupportedBds     = "1.26.60";

bool environmentReady() { return static_cast<bool>(ll::service::getLevel()); }

} // namespace

FakeActorMod& FakeActorMod::getInstance() {
    static FakeActorMod instance;
    return instance;
}

FakeActorMod::FakeActorMod() : mSelf(*ll::mod::NativeMod::current()) {}

bool FakeActorMod::load() {
    mLog = std::make_unique<infra::Log>(getSelf().getLogger());

    mConfigFile = std::make_unique<infra::ConfigFile>(getSelf().getConfigDir() / "config.json", mLog.get());
    auto config = mConfigFile->load();

    mLang = std::make_unique<infra::LangStore>(getSelf().getLangDir(), mLog.get());
    mLang->ensureFiles();

    mStore    = std::make_unique<infra::JsonActorStore>(getSelf().getDataDir() / "actors.json", mLog.get());
    mGateway  = std::make_unique<infra::SimulatedPlayerGateway>();
    mService  = std::make_unique<domain::FakeActorService>(config, *mStore, *mGateway);
    mCommands = std::make_unique<entry::CommandEntry>(*mService, *mLang, *mLog);
    mEvents   = std::make_unique<entry::EventEntry>(*mService, *mLang, *mLog);

    mLog->info(std::string{"FakeActor 载入完成，支持 LL "} + kSupportedLlmLine + " / BDS " + kSupportedBds);
    return true;
}

bool FakeActorMod::enable() {
    // 版本守卫：环境没就绪就拒绝 enable，不半加载。
    if (!environmentReady()) {
        mLog->error(std::string{"未检测到服务器世界，拒绝启用。本模组只支持 LL "} + kSupportedLlmLine +
                    " / BDS " + kSupportedBds + "，请检查版本与加载顺序。");
        return false;
    }

    if (auto status = mService->initialize(); !status.ok()) {
        mLog->error(std::string{"初始化失败（"} + std::string{core::toString(status.code)} +
                    "），请检查 data/actors.json 权限与内容");
        return false;
    }

    if (!mCommands->registerCommand()) {
        // 命令没注册上等于半残：把刚补生成的假人收回去，别留下关不掉的实体。
        (void)mService->despawnAll();
        return false;
    }
    if (!mEvents->subscribe()) {
        (void)mService->despawnAll();
        return false;
    }

    const auto quota = mService->quota();
    mLog->info(mLang->text("mod.enabled", {std::to_string(quota.maxPerOwner), std::to_string(quota.maxTotal)}));
    return true;
}

bool FakeActorMod::disable() {
    if (mEvents) {
        mEvents->unsubscribe();
    }
    if (mService) {
        // 停用/热重载时断开假人，避免实体挂在世界里跟着重载后的新实例对不上号。
        const int removed = mService->despawnAll();
        if (mLog && removed > 0) {
            mLog->info("停用前已断开假人 " + std::to_string(removed) + " 个");
        }
    }
    if (mLog) {
        mLog->info(mLang ? mLang->text("mod.disabled") : "FakeActor disabled");
    }
    return true;
}

} // namespace fakeactor

LL_REGISTER_MOD(fakeactor::FakeActorMod, fakeactor::FakeActorMod::getInstance());
