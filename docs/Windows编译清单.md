
Enter file contents here
# FakeActor · Windows 编译清单（10 分钟版）

> 只要一台 Windows 10/11 x64 电脑，装一次环境，之后每次编译两条命令。

## 一次性准备（约 20 分钟，装完不用再动）

1. **Visual Studio 2022 Community**（免费）
   安装器里勾这三项：
   - 「使用 C++ 的桌面开发」
   - 「适用于 Windows 的 C++ Clang 工具」（本工程用 `clang-cl`，缺它必报找不到编译器）
   - 「Windows 10/11 SDK」
2. **xmake**：PowerShell 里执行
   ```powershell
   irm https://xmake.io/psget.text | iex
   ```
   装完 `xmake --version` 能打印版本即成功。
3. **LeviLamina 运行环境（lip）**：从 GitHub 下 `lip-windows-x64.zip`，解压出 `lip.exe`，
   然后
   ```powershell
   lip install github.com/LiteLDev/LeviLamina@26.60.9
   ```
   （这条会下载并安装 LL 到当前目录，取代 `xmake` 包里自带的构建）

## 每次编译（两条命令）

```powershell
cd FakeActor
xmake config --mode=release --arch=x64 --yes
xmake -y
```

产物：`build\windows\x64\release\FakeActor.dll`

## 装进服务器

1. 把 `FakeActor.dll` 放进 `mods\FakeActor\`
2. 启动 BDS，控制台敲 `fakeactor list`
3. 正常会回 `FakeActor: 0 个假人`（或你已有的记录）

## 常见报错对照

| 报错 | 原因 | 处理 |
|---|---|---|
| `cannot get toolchain clang-cl` | VS 没勾 Clang 组件 | 回去补装「适用于 Windows 的 C++ Clang 工具」 |
| `cannot found the 'levilamina' package` | 没装 lip 或网络不通 | 先 `lip install github.com/LiteLDev/LeviLamina@26.60.9` |
| `fatal error C1083: 无法打开包括文件: "ll/api/mod/NativeMod.h"` | LL 头路径没进 include | 确认 lip 装在同级目录，`xmake config` 重新生成 |
| 链接报 `unresolved external symbol ... SimulatedPlayer` | LL 版本不匹配 | 确认 lip 装的是 `26.60.9`，与 `lip.toml` 里 `26.60.*` 对应 |
| 编译很慢（首次 5-15 分钟） | LL 走源码构建 | 正常，第二次起走缓存 |

## 编不出来怎么办

把 `xmake -y` 输出的**前 20 行**发我，我按真实报错改代码；
不要只发一句“报错了”，日志里第一处 `error:` 才是根因。
