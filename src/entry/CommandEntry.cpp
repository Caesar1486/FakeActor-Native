#include "entry/CommandEntry.h"

#include <cstdio>
#include <string>

#include "ll/api/command/CommandHandle.h"
#include "ll/api/command/CommandRegistrar.h"
#include "ll/api/command/Optional.h"

#include "mc/server/commands/CommandOrigin.h"
#include "mc/server/commands/CommandOutput.h"
#include "mc/server/commands/CommandPermissionLevel.h"
#include "mc/world/actor/player/Player.h"

namespace fakeactor::entry {

// 参数结构体不能放进匿名命名空间：pfr 的成员名反射要用 extern 的 fake_object，
// 匿名命名空间的类型没有外部链接，clang-cl 会报 "type does not have linkage"。
// 另外 Optional<std::string> 会和 string 的多个构造函数打架，名字一律用必填 string +
// 每个子命令各注册一个重载（.text("status") 之类），这也是 LL 自己那些命令的写法。
struct EmptyParams {};

struct AddParams {
    std::string                  name;
    ll::command::Optional<float> x;
    ll::command::Optional<float> y;
    ll::command::Optional<float> z;
};

struct NameParams {
    std::string name;
};

namespace {

struct OriginInfo {
    std::string owner{"Console"};
    core::Vec3f position{};
    int         dimension{};
    bool        isPlayer{false};
};

OriginInfo readOrigin(CommandOrigin const& origin) {
    OriginInfo info;
    Actor*     entity = origin.getEntity();
    if (entity != nullptr && entity->isPlayer()) {
        // isPlayer() 已判定，static_cast 安全；工程无 RTTI，不能用 dynamic_cast。
        auto* player = static_cast<Player*>(entity);
        info.owner     = player->getRealName();
        info.isPlayer  = true;
        info.dimension = static_cast<int>(player->getDimensionId());
        Vec3 const& pos = player->getPosition();
        info.position   = core::Vec3f{pos.x, pos.y, pos.z};
    }
    return info;
}

char const* errorKey(core::ErrorCode code) {
    switch (code) {
    case core::ErrorCode::InvalidName:
        return "err.invalid_name";
    case core::ErrorCode::NameTaken:
        return "err.name_taken";
    case core::ErrorCode::OwnerQuotaExceeded:
        return "err.owner_quota";
    case core::ErrorCode::GlobalQuotaExceeded:
        return "err.global_quota";
    case core::ErrorCode::NotFound:
        return "err.not_found";
    case core::ErrorCode::SpawnFailed:
        return "err.spawn_failed";
    case core::ErrorCode::PersistFailed:
        return "err.persist_failed";
    case core::ErrorCode::Disabled:
        return "err.disabled";
    case core::ErrorCode::InvalidPosition:
        return "err.invalid_position";
    default:
        return "err.unknown";
    }
}

std::string formatFloat(float value) {
    char buffer[32]{};
    std::snprintf(buffer, sizeof(buffer), "%.1f", static_cast<double>(value));
    return std::string{buffer};
}

} // namespace

bool CommandEntry::registerCommand() {
    // 热重载时 enable() 会再进来一次，重复注册会造成同名重载叠加，这里必须幂等。
    if (mRegistered) {
        return true;
    }

    auto& command = ll::command::CommandRegistrar::getInstance(false).getOrCreateCommand(
        "fakeactor",
        mLang.text("help.title"),
        CommandPermissionLevel::GameDirectors
    );
    command.alias("fa");

    auto printHelp = [this](CommandOutput& output) {
        output.success("{}", mLang.text("help.title"));
        output.success("{}", mLang.text("help.line1"));
        output.success("{}", mLang.text("help.line2"));
        output.success("{}", mLang.text("help.line3"));
        output.success("{}", mLang.text("help.line4"));
    };

    // 裸 /fakeactor 和 /fakeactor help 都打印用法。
    command.overload<EmptyParams>().execute(
        [this, printHelp](CommandOrigin const&, CommandOutput& output, EmptyParams const&) { printHelp(output); }
    );
    command.overload<EmptyParams>().text("help").execute(
        [this, printHelp](CommandOrigin const&, CommandOutput& output, EmptyParams const&) { printHelp(output); }
    );

    command.overload<EmptyParams>().text("status").execute(
        [this](CommandOrigin const&, CommandOutput& output, EmptyParams const&) {
            auto snap = mService.snapshot();
            output.success(
                "{}",
                mLang.text("status.body", {
                    snap.enabled ? "true" : "false",
                    std::to_string(snap.total),
                    std::to_string(snap.maxTotal),
                    std::to_string(snap.alive),
                    std::to_string(snap.maxPerOwner)
                })
            );
        }
    );

    command.overload<EmptyParams>().text("list").execute(
        [this](CommandOrigin const&, CommandOutput& output, EmptyParams const&) {
            auto records = mService.list();
            if (records.empty()) {
                output.success("{}", mLang.text("list.empty"));
                return;
            }
            output.success("{}", mLang.text("list.header", {std::to_string(records.size())}));
            for (auto const& record : records) {
                output.success(
                    "{}",
                    mLang.text("list.item", {
                        record.name,
                        record.owner,
                        std::to_string(record.dimension),
                        formatFloat(record.pos.x),
                        formatFloat(record.pos.y),
                        formatFloat(record.pos.z)
                    })
                );
            }
        }
    );

    // add 的坐标可选：不给就用执行者当前位置；给就必须三个都给（单一重载里逐个 optional 会让
    // BDS 允许只给 x 的半截输入）。
    command.overload<AddParams>()
        .text("add")
        .required("name")
        .optional("x")
        .optional("y")
        .optional("z")
        .execute([this](CommandOrigin const& origin, CommandOutput& output, AddParams const& params) {
            const OriginInfo info = readOrigin(origin);

            core::Vec3f pos = info.position;
            if (params.x && params.y && params.z) {
                pos = core::Vec3f{*params.x, *params.y, *params.z};
            }
            auto status = mService.add(info.owner, params.name, pos, info.dimension);
            if (!status.ok()) {
                output.error("{}", mLang.text(errorKey(status.code)));
                return;
            }
            output.success(
                "{}",
                mLang.text("add.ok", {params.name, formatFloat(pos.x), formatFloat(pos.y), formatFloat(pos.z)})
            );
        });

    command.overload<NameParams>().text("remove").required("name").execute(
        [this](CommandOrigin const&, CommandOutput& output, NameParams const& params) {
            auto status = mService.remove(params.name);
            if (!status.ok()) {
                output.error("{}", mLang.text(errorKey(status.code)));
                return;
            }
            output.success("{}", mLang.text("remove.ok", {params.name}));
        }
    );

    mRegistered = true;
    mLog.info("命令 /fakeactor（别名 /fa）已注册");
    return true;
}

} // namespace fakeactor::entry
