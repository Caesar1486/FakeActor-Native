
Enter file contents here
@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0.."

echo [1/3] 检查工具链
where xmake >nul 2>nul || (
    echo 未找到 xmake。先装它： https://xmake.io  或  powershell -c "irm https://xmake.io/psget.text | iex"
    exit /b 1
)
xmake --version | findstr /i "xmake"

echo [2/3] 配置 Release x64 ^(需要 VS2022 的 C++ 工具链^)
xmake config --mode=release --arch=x64 --yes || exit /b 1

echo [3/3] 编译
xmake -y || exit /b 1

for /r build %%f in (FakeActor.dll) do echo 产物： %%f
echo.
echo 装进服务器：把 FakeActor.dll 放进 mods\FakeActor\ ，启动 BDS，
echo 控制台敲 fakeactor list 看是否生效。
