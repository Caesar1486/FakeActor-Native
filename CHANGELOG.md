
Enter file contents here
# CHANGELOG

## 26.60.0（阶段 1，未上架）

### Added
- 原生 C++ 实现（LeviLamina 26.60.x / BDS 1.26.60），不再依赖 LSE。
- 指令 `/fakeactor`（别名 `/fa`）：`help / status / list / add / remove`。
- 用 BDS 自带 `SimulatedPlayer` 生成假人（无伪造 XUID、不改玩家列表）。
- `data/actors.json` 原子写持久化；重启自动补回缺失假人；进服补生成限流 1 个/次。
- 配置 schema（version=1）+ 越界钳制 + 坏类型回退，不崩服。
- i18n：`lang/zh_CN.json`、`lang/en_US.json`，缺失时用内置文案补写。
- 日志分级 + 500ms 同文案限流 + 长十六进制/数字串掩码。
- core/domain 离线单测（名称、配额、钳制、去重、先落盘后生成的回滚）。

### Known
- 假人行为（寻路/战斗/背包）未实现，阶段 2 补。
- 运行期只守“世界是否就绪”；版本拦截依赖 lip.toml 的 `26.60.*` 依赖。
- 编译与 BDS 冒烟在 GitHub Actions 完成，本机（Linux，无 clang-cl/BDS）不做真机声明。
