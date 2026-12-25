# CHANGELOG

## 0.1.1

- 适配 LeviLamina 26.60.14（BDS 1.26.60），CI 冒烟与依赖版本同步。
- README 补安装、配置、数据与行为说明。
- 构建标签打起来自动出 Release：`FakeActor-server-windows-x64.zip`。

## 0.1.0

- 原生 C++ 实现（LeviLamina 26.60.x / BDS 1.26.60），不依赖 LSE。
- 指令 `/fakeactor`（别名 `/fa`）：`help / status / list / add / remove`。
- 用 BDS 自带 `SimulatedPlayer` 生成假人，不伪造 XUID、不改玩家列表。
- `data/actors.json` 原子写持久化；重启自动补回缺失假人；进服补生成限流 1 个/次。
- 配置 schema（version=1）+ 越界钳制 + 坏类型回退。
- i18n：`lang/zh_CN.json`、`lang/en_US.json`，缺失时用内置文案补写。
- 日志分级 + 500ms 同文案限流 + 长十六进制/数字串掩码。
- core/domain 离线单测：名称、配额、钳制、去重、先落盘后生成的回滚。