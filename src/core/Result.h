
Enter file contents here
#pragma once

#include <string_view>
#include <utility>

namespace fakeactor::core {

// 构建开启了 set_exceptions("none") + /EHa，内部一律不用异常表达失败。
enum class ErrorCode {
    Ok = 0,
    InvalidName,
    NameTaken,
    OwnerQuotaExceeded,
    GlobalQuotaExceeded,
    NotFound,
    SpawnFailed,
    PersistFailed,
    Disabled,
    InvalidPosition,
};

constexpr std::string_view toString(ErrorCode code) noexcept {
    switch (code) {
    case ErrorCode::Ok:
        return "ok";
    case ErrorCode::InvalidName:
        return "invalid_name";
    case ErrorCode::NameTaken:
        return "name_taken";
    case ErrorCode::OwnerQuotaExceeded:
        return "owner_quota_exceeded";
    case ErrorCode::GlobalQuotaExceeded:
        return "global_quota_exceeded";
    case ErrorCode::NotFound:
        return "not_found";
    case ErrorCode::SpawnFailed:
        return "spawn_failed";
    case ErrorCode::PersistFailed:
        return "persist_failed";
    case ErrorCode::Disabled:
        return "disabled";
    case ErrorCode::InvalidPosition:
        return "invalid_position";
    }
    return "unknown";
}

struct Status {
    ErrorCode code{ErrorCode::Ok};

    constexpr Status() noexcept = default;
    constexpr explicit Status(ErrorCode value) noexcept : code(value) {}

    [[nodiscard]] constexpr bool ok() const noexcept { return code == ErrorCode::Ok; }
    [[nodiscard]] constexpr explicit operator bool() const noexcept { return ok(); }
};

template <class T>
struct Expected {
    T         value{};
    ErrorCode code{ErrorCode::Ok};

    [[nodiscard]] constexpr bool ok() const noexcept { return code == ErrorCode::Ok; }
    [[nodiscard]] constexpr explicit operator bool() const noexcept { return ok(); }
};

} // namespace fakeactor::core
