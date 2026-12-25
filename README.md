# FakeActor

BDS + LeviLamina 原生 C++ 假人（SimulatedPlayer）管理。生成的是服务端自带的模拟玩家，不伪造 XUID、不改玩家列表；配额、持久化、重启补回都在这个 dll 里做，不依赖 LSE。

## 装

1. 服务端先装好 LeviLamina 26.60.x（BDS 1.26.60）
2. 解压 `FakeActor-server-windows-x64.zip`，把 `FakeActor/` 整个放进 `mods/`
3. 起服。第一次会在 `mods/FakeActor/` 下生成 `config/config.json`、`lang/`、`data/`

```
mods/
└── FakeActor/
    ├── FakeActor.dll
    ├── manifest.json
    ├── config/
    │   └── config.json      ← 第一次启动才有
    ├── lang/
    └── data/
        └── actors.json      ← 假人注册表
```

默认配置就能用。

## 命令

权限 `GameDirectors`（OP 2 级），`/fakeactor` 和 `/fa` 等价。

| 命令 | 干什么 |
| --- | --- |
| `/fakeactor` 或 `/fa` | 帮助 |
| `/fakeactor status` | 是否启用、总数/上限、存活数 |
| `/fakeactor list` | 列出全部假人：拥有者、维度、坐标 |
| `/fakeactor add <名字> [x y z]` | 生成假人；不填坐标用执行者当前位置 |
| `/fakeactor remove <名字>` | 删除假人 |

## 配置

`mods/FakeActor/config/config.json`，第一次启动自动生成。

| 键 | 默认 | 说明 |
| --- | --- | --- |
| `enabled` | `true` | 总开关 |
| `maxActorsPerOwner` | `2` | 每个玩家的假人上限，钳到 1..32 |
| `maxActorsTotal` | `16` | 全服假人上限，钳到 1..256 |
| `maxNameLength` | `16` | 名字长度上限，钳到 3..16 |
| `reservedNames` | `admin,server,console` | 保留名，不能用作假人名 |
| `respawnOnLoad` | `true` | 启动时把注册表里缺失的假人补回来 |

越界值钳到边界，类型不对回退默认，控制台留一条中文告警，不会因此崩服。

## 行为

- 生成的是静态假人：站着不动，不做寻路、战斗、使用物品
- 假人记在 `data/actors.json`（名字、拥有者 XUID、维度、坐标），重启后按 `respawnOnLoad` 补生成
- 删除以注册表为准：实体被外部清掉后，`remove` 仍能摘掉记录，不会重启又复活
- 玩家进服时如果注册表里有他的假人但世界不在了，限流补生成，每次进服最多补一个
- 名字查重、保留名校验、坐标越界钳制分别在生成前做

## 自己编

要 Windows、xmake + clang-cl：

```
xmake f -y -p windows -a x64 -m release --toolchain=clang-cl
xmake -y
```

产物在 `bin/`，modpacker 打成 `FakeActor/` 目录。

core 与 domain 不依赖 LeviLamina，Linux 上就能跑：

```
g++ -std=c++20 -Wall -Wextra -I src tests/core_tests.cpp src/core/*.cpp -o t && ./t
g++ -std=c++20 -Wall -Wextra -I src tests/domain_tests.cpp src/core/*.cpp src/domain/*.cpp -o t2 && ./t2
```

## 许可

MIT，见 `LICENSE`。