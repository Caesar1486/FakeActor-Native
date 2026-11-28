-- FakeActor · LeviLamina native mod
-- 结构与参数对齐官方模板 LiteLDev/levilamina-mod-template（2026-11 快照），只改 target 名与文件集合。
add_rules("mode.debug", "mode.release")

add_repositories("levimc-repo https://github.com/LiteLDev/xmake-repo.git")

option("target_type")
    set_default("server")
    set_values("server", "client")
option_end()

add_requires("levilamina", {configs = {target_type = get_config("target_type")}})
add_requires("levibuildscript")

if not has_config("vs_runtime") then
    set_runtimes("MD")
end

target("FakeActor")
    add_rules("@levibuildscript/linkrule")
    add_rules("@levibuildscript/modpacker") -- 没有它只会产出裸 DLL，不会生成 mods/FakeActor/ 目录
    if is_plat("windows") then
        add_defines("NOMINMAX", "UNICODE", "_HAS_CXX23=1")
        set_exceptions("none") -- 与 /EHa 冲突；本项目内部完全不使用异常
        add_cxflags("/EHa", "/utf-8", "/W4", "/w44265", "/w44289", "/w44296", "/w45263",
                    "/w44738", "/w45204")
        -- 固定 MSVC：CI runner 自带 LLVM 会被 cmake 当成默认编译器，与新版 MSVC STL
        -- 版本不匹配会触发 STL1000；MSVC 才是 LL 头/导入库的 ABI 口径
        set_toolchains("msvc")
    end
    add_packages("levilamina")
    set_kind("shared")
    set_languages("c++20") -- 模板是 C++20，不擅自提到 23
    set_symbols("debug")
    add_headerfiles("src/**.h")
    add_files("src/**.cpp")
    add_includedirs("src")
    -- 语言文件随包分发；即使没带上，LangStore 也会在首次启动时补写内置文案
    add_installfiles("resources/lang/*.json", {prefixdir = "lang"})
