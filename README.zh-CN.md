<!-- Potreby README · 简体中文 · top-tier repository identity v1 -->
<!-- Potreby / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="Potreby editorial identity cover" width="100%" />
<h1>Potreby — 原生 Linux 战术格斗游戏</h1>
<p><strong>规划交锋，锁定八个动作，观看确定性战斗模拟结算。</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## 项目概览

Potreby 是一款面向 Linux 的原生格斗游戏原型，核心玩法是战术规划，而非实时按键输入。每回合开始前双方编排有序行动计划；双方锁定计划后，游戏在确定性的 60 Hz 模拟中自动结算交锋。Potreby 是使用引擎的独立游戏应用，与可复用的 HopeYouRise 引擎项目分开。

## 玩法能力

- 八步回合规划：每方必须提交恰好八个有序格子，每格为 Hand、Foot 或 Guard。
- 确定性结算：双方锁定计划后才开始结算；结算期间不接受手动移动和攻击。
- 当前角色目录包含 29 名具名格斗者；预留的第 30 个位置不可选。
- 九个竞技场，以及版本化的角色、场地和资源数据。
- 战斗几何包括 hitbox、hurtbox 与 pushbox 接触、防御、hitstop、眩晕、冲突和互换命中。
- 新增的 15 名角色拥有 pose-atlas 素材；原有 14 名角色使用肖像图集及矢量/程序化回退素材，动画工作仍在推进。

## 回合结构

```text
选择角色与场地 → 编排八个 Hand / Foot / Guard 格子 → 双方锁定计划 → 自动结算交锋 → 查看结果。
```

## 快速开始

需要 Ubuntu/Debian、C++20 工具链、CMake、X11 开发文件和 libpng 开发文件。启动前请安装依赖。

安装构建依赖：

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libpng-dev
```

克隆并启动项目：

```bash
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby
bash run-potreby.sh
```

## 构建与验证

构建项目并运行验证套件：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
reaper reaper/tools/validate_project_data.rpr
reaper reaper/tools/validate_asset_manifests.rpr
```

## 范围与成熟度

Potreby 是具有明确实现边界的原型。角色目录、图集、规划系统和战斗模拟并不意味着所有角色动画、视觉效果或产品功能都已完成。评估成熟度前请查阅当前实现状态与生产就绪清单。Python 到 Reaper 的 AST 迁移只有在语义、运行时、错误、边界和恢复一致性测试全部通过后才算完成。

## 架构职责

Potreby 负责自己的角色阵容、竞技场、战斗配置、表现与平衡。HopeYouRise 是独立的可复用游戏引擎，并非本游戏的名称。Reaper 负责游戏域策略、数据验证和工作流编排；经验证的原生代码负责实时运行边界。

## 文档

- [Controls guide](src/02-Current-Source/v0.4.0/docs/controls.md)
- [Active implementation status](src/02-Current-Source/v0.4.0/docs/status.md)
- [Production readiness checklist](docs/PRODUCTION_READINESS_2027-01-01.md)
- [Project Atlas](docs/PROJECT_ATLAS.md)
- [Documentation](docs/)
- [Contributing](docs/CONTRIBUTING_2.md)
- [License](LICENSE)

## 参与贡献与许可

Contributions should respect the documented game/engine boundary and the implementation status. See [CONTRIBUTING.md](docs/CONTRIBUTING_2.md) and [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). The project is a tactical fighting-game prototype; current maturity is documented explicitly.</sub>

## 视觉识别与证据

封面是品牌编辑视觉，并非游戏截图。角色图集、战斗流程图和概念界面用于解释设计，不能证明某个构建版本正在运行。真实游戏画面必须注明游戏版本、提交、Linux 环境、渲染路径和场景种子。画面应准确展示已实现的八步计划与确定性结算，不得把尚未实现的功能合成进截图。

---

> 谋定而后动，动则有序。
