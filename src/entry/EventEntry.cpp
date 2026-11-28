#include "entry/EventEntry.h"

#include "ll/api/event/player/PlayerJoinEvent.h"
#include "mc/server/ServerPlayer.h"

namespace fakeactor::entry {

bool EventEntry::subscribe() {
    if (mJoinListener) {
        return true; // 已经订过，热重载不重复注册
    }

    mJoinListener = ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerJoinEvent>(
        [this](ll::event::PlayerJoinEvent& event) noexcept {
            // 事件回调跨 ABI：不许抛异常（工程已关异常），只用返回值/日志表达问题。
            auto const& player = event.self();
            // 假人自己也是 Player，会再触发一次 PlayerJoinEvent；不挡掉会变成链式生成。
            if (player.isSimulatedPlayer()) {
                return;
            }
            const auto  snap   = mService.snapshot();
            mLog.debug(mLang.text("event.join", {player.getRealName(), std::to_string(snap.alive)}));

            // 重启后实体可能没被补回来；每次进服最多补一个，避免多人同时进服时卡主线程。
            if (const int revived = mService.reconcile(1); revived > 0) {
                mLog.info("进服触发补生成假人 " + std::to_string(revived) + " 个");
            }
        }
    );
    if (!mJoinListener) {
        mLog.error("PlayerJoinEvent 订阅失败");
        return false;
    }
    mLog.info("事件 PlayerJoinEvent 已订阅");
    return true;
}

void EventEntry::unsubscribe() {
    if (!mJoinListener) {
        return;
    }
    // 不摘监听器，热重载后同一次进服会被处理两遍，甚至持有已析构的 service。
    (void)ll::event::EventBus::getInstance().removeListener(mJoinListener);
    mJoinListener.reset();
}

} // namespace fakeactor::entry
