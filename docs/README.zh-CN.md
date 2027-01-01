<div align="center">
<p align="center"><img src="docs/readme-preview/overview.svg" alt="Potreby 游戏项目矢量概览" width="100%" /></p>
<p align="center"><img src="POTREBY_Impact_03_Illidia_vs_Blob.gif" alt="Potreby 战术战斗预览" width="49%" /> <img src="design-system/native-views-2027/potreby-application-atlas.svg" alt="Potreby 角色与玩法图谱" width="49%" /></p>

# Potreby — Linux 原生战术格斗游戏

**规划交锋、锁定八个动作，并观看确定性的战斗模拟完成结算。**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Core-C%2B%2B20-171717?style=for-the-badge" alt="C++20" />
<img src="https://img.shields.io/badge/Simulation-60_Hz-f0c94a?style=for-the-badge" alt="60 Hz 模拟" />
<img src="https://img.shields.io/badge/Combat-8--step_planning-171717?style=for-the-badge" alt="八步规划" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="四种语言" />
</div>

Potreby 是一款面向 Linux 的原生格斗游戏原型，核心是有计划的战术选择，而非实时按键操作。每回合开始前，双方分别准备有序计划；当两份计划都锁定后，系统在确定性的 60 Hz 模拟中自动结算交锋。

## 游戏机制与内容

- **八步回合规划：**双方各自提交恰好八个有序单元，每个单元为 Hand、Foot 或 Guard。
- **确定性结算：**双方计划锁定后完整结算回合；结算期间不接受手动移动或攻击输入。
- **当前名册包含 29 名具名角色；**第 30 个预留位置不可选择。
- **九个竞技场**以及版本化的角色、场地和资源数据。
- **战斗几何：**hitbox、hurtbox 与 pushbox 接触，防御、hitstop、stun、clash 和 trade。
- **视觉覆盖情况：**新增的 15 名角色具有 pose atlas 素材；原有 14 名角色使用肖像图集与矢量/程序化回退方案，动画工作仍在继续。

## 回合流程

选择角色与竞技场 → 准备八个 Hand / Foot / Guard 单元 → 锁定双方计划 → 自动结算交锋 → 查看结果。

## 构建与验证

在 Ubuntu/Debian 上安装主机依赖：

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

构建并运行验证：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
reaper reaper/tools/validate_project_data.rpr
reaper reaper/tools/validate_asset_manifests.rpr
```

## 操作与项目导航

- [操作指南](02-Current-Source/v0.4.0/docs/controls.md)
- [当前实现状态](02-Current-Source/v0.4.0/docs/status.md)
- [生产就绪检查清单](docs/PRODUCTION_READINESS_2027-01-01.md)
- [Project Atlas](PROJECT_ATLAS.md)
- [文档](docs/)

## 范围与成熟度

Potreby 是一个具有明确实现边界的原型。角色目录、图集、回合规划与模拟系统的存在，并不意味着所有角色动画、视觉效果或生产功能都已完成。请结合实现状态与生产就绪文档评估当前版本。

## 项目维护者

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [贡献指南](CONTRIBUTING.md) · [许可证](LICENSE)
