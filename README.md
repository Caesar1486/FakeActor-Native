# FakeActor（LeviLamina 版）

假人（SimulatedPlayer）管理：配额、持久化、状态查询。原生 C++ mod，不依赖 LSE 运行时。

支持版本：**BDS 1.26.60 / LeviLamina 26.60.x**（win-x64）

## 安装（3 步）

1. 服务器根目录执行 `lip install github.com/LiteLDev/LeviLamina`
2. 把发布包里的 `FakeActor/` 整个目录放到 `mods/`
3. 启动服务器。首次启动会自动生成 `mods/FakeActor/config/config.json`、`mods/FakeActor/lang/`、`mods/FakeActor/data/`

不需要手工改配置即可用。

## 指令

| 指令 | 说明 |
|---|---|
| `/fakeactor` 或 `/fa` | 帮助 |
| `/fakeactor status` | 状态：是否启用、总数/上限、存活数 |
| `/fakeactor list` | 列出所有假人（拥有者/维度/坐标） |
| `/fakeactor add <名字> [x y z]` | 生成假人；不填坐标则用你当前位置 |
| `/fakeactor remove <名字>` | 删除假人 |

权限：`GameDirectors`（OP 2 级）。普通玩家无法执行——LL 没有 Bukkit 式权限节点，这是原版命令权限等级。

## 配置（`mods/FakeActor/config/config.json`）

| 键 | 默认 | 说明 |
|---|---|---|
| `enabled` | true | 总开关 |
| `maxActorsPerOwner` | 2 | 每个玩家上限（1-32） |
| `maxActorsTotal` | 16 | 全服上限（1-256） |
| `maxNameLength` | 16 | 名字长度上限（3-16） |
| `reservedNames` | admin,server,console | 保留名，逗号分隔 |
| `respawnOnLoad` | true | 启动时把缺失的假人补回来 |

坏值不会崩服：越界钳到边界、类型错误回退默认，控制台留一条中文告警。

## 行为边界（阶段 1）

- 已实现：生成静态假人、删除、列表、状态、数据持久化、重启补回、进服补一个缺失假人。
- 未实现（阶段 2）：假人行为循环（走动/攻击/使用物品）、假人背包、共享权限、GUI 面板。
- 假人删除以注册表为准：实体被外部清掉后，`remove` 仍能摘掉记录，不会重启又复活。

## 构建

```bash
xmake f -y -p windows -a x64 -m release
xmake -y
```

产物：`bin/FakeActor/FakeActor.dll + manifest.json`（modpacker 生成）。

CI 已在 Windows 跑通闭环（run #51）：clang-cl 编 LL 26.60 → 出 dll → BDS 真加载 → 控制台
`fakeactor add Bot1 0 64 0` 生成模拟玩家 → 重启后自动补回。

离线单测（不需要 LL）：

```bash
g++ -std=c++20 -Wall -Wextra -I src tests/core_tests.cpp src/core/*.cpp -o t && ./t
g++ -std=c++20 -Wall -Wextra -I src tests/domain_tests.cpp src/core/*.cpp src/domain/*.cpp -o t2 && ./t2
```

## 目录结构

```
src/core    纯逻辑（名称/配额/坐标钳制/注册表/配置归一化），无 LL 依赖
src/domain  业务服务 + 端口接口（存储、实体网关）
src/infra   LL 与文件实现（SimulatedPlayer 网关、JSON 持久化、配置、i18n、日志）
src/entry   命令与事件注册
src/mod     模组生命周期
```

## 许可

MIT，见 `LICENSE`。
