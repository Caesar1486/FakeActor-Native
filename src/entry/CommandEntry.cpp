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

namespace {

// 用枚举 + Optional 做子命令：这是 LL 命令参数的原生写法，
// 不用自己拆字符串，控制台的自动补全也能直接给出 add/remove/list/status。
enum class Action : char { help, status, list, add, remove };

struct EmptyParams {};

struct Params {
    // 第一个参数必须是必填的枚举：LL 会把整个 overload 生成成"零参数"，
    // 任何 token 都会被当成多余输入报 Syntax error: Unexpected。
    Action                             action;
    ll::command::Optional<std::string> name;
    ll::command::Optional<float>       x;
    ll::command::Optional<float>       y;
    ll::command::Optional<float>       z;
};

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

    // 枚举参数必须先注册成 Bedrock 的 enum，否则解析器不认识 status/add/list，
    // 控制台只会回一句 Syntax error: Unexpected "status"。
    ll::command::CommandRegistrar::getInstance(false).tryRegisterEnum<Action>();

    auto& command = ll::command::CommandRegistrar::getInstance(false).getOrCreateCommand(
        "fakeactor",
        mLang.text("help.title"),
        CommandPermissionLevel::GameDirectors
    );
    command.alias("fa");

    command.overload<EmptyParams>().execute(
        [this](CommandOrigin const&, CommandOutput& output, EmptyParams const&) {
            output.success("{}", mLang.text("help.title"));
            output.success("{}", mLang.text("help.line1"));
            output.success("{}", mLang.text("help.line2"));
            output.success("{}", mLang.text("help.line3"));
            output.success("{}", mLang.text("help.line4"));
        }
    );

    command.overload<Params>().execute([this](CommandOrigin const& origin, CommandOutput& output, Params const& params) {
        const OriginInfo info = readOrigin(origin);

        switch (params.action) {
        case Action::help: {
            output.success("{}", mLang.text("help.title"));
            output.success("{}", mLang.text("help.line1"));
            output.success("{}", mLang.text("help.line2"));
            output.success("{}", mLang.text("help.line3"));
            output.success("{}", mLang.text("help.line4"));
            break;
        }
        case Action::status: {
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
            break;
        }
        case Action::list: {
            auto records = mService.list();
            if (records.empty()) {
                output.success("{}", mLang.text("list.empty"));
                break;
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
            break;
        }
        case Action::add: {
            if (!params.name) {
                output.error("{}", mLang.text("err.invalid_name"));
                break;
            }
            core::Vec3f pos = info.position;
            if (params.x && params.y && params.z) {
                pos = core::Vec3f{*params.x, *params.y, *params.z};
            }
            auto status = mService.add(info.owner, *params.name, pos, info.dimension);
            if (!status.ok()) {
                output.error("{}", mLang.text(errorKey(status.code)));
                break;
            }
            output.success(
                "{}",
                mLang.text("add.ok", {
                    *params.name,
                    formatFloat(pos.x),
                    formatFloat(pos.y),
                    formatFloat(pos.z)
                })
            );
            break;
        }
        case Action::remove: {
            if (!params.name) {
                output.error("{}", mLang.text("err.not_found"));
                break;
            }
            auto status = mService.remove(*params.name);
            if (!status.ok()) {
                output.error("{}", mLang.text(errorKey(status.code)));
                break;
            }
            output.success("{}", mLang.text("remove.ok", {*params.name}));
            break;
        }
        }
    });

    mRegistered = true;
    mLog.info("命令 /fakeactor（别名 /fa）已注册");
    return true;
}

} // namespace fakeactor::entry
