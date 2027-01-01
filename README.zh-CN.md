# Potreby — 原生 Linux 战术格斗游戏

> 基于 C++20 的格斗游戏原型：每个回合先规划八步战术序列，再由确定性模拟自动结算。

[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

<p align="center"><img src="POTREBY_Impact_03_Illidia_vs_Blob.gif" alt="Potreby tactical fighting game visual preview" width="100%"></p>
<p align="center"><sub>Gameplay preview from the current prototype; not a claim that every fighter animation is complete.</sub></p>

Potreby 是一款面向 Linux 的原生游戏原型，核心玩法强调战术规划，而非实时按键输入。每个回合开始前，双方先准备有序计划；双方锁定计划后，系统通过确定性的 60 Hz 模拟自动结算交锋。

## 游戏机制与内容

- **29 名已命名角色**：当前阵容目录包含 29 名角色；第 30 个预留位置不可选。
- **八步回合规划：** 每方必须提交恰好八个有序单元，每格选择 Hand、Foot 或 Guard。
- **确定性结算：** 双方锁定计划后，整回合自动运行；结算期间不接受手动移动或攻击输入。
- **角色与场地数据：** 版本化定义和资源清单与源码一起维护。
- **不同程度的视觉资源覆盖：** 新增的 15 名角色拥有 pose atlas 素材；原有 14 名角色使用 portrait atlas 和矢量/程序化备用方案，动画工作仍在继续。

## 项目状态

Potreby 目前是原型。阵容中存在某个角色，并不代表其完整逐帧动画已经完成。动画覆盖、战斗平衡、视觉呈现和更广泛的玩法验证仍在开发中。

当前目标平台为 **Linux x86_64 + X11**。不宣称支持 Windows 或 macOS 构建。在线 PvP、rollback 网络和观战模式不是已发布功能。

## 环境要求

- 使用 X11 桌面会话的 Linux x86_64。
- C++20 编译器和 CMake 3.20 或更新版本。
- X11 与 libpng 开发包。
- 用于资源组装和项目数据验证的 Python 3。

Debian 或 Ubuntu：

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libpng-dev python3
```

## 快速开始

```bash
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby
bash run-potreby.sh
```

启动脚本会配置 CMake 构建、编译原生游戏并启动应用。需要可用的 X11 显示环境。

## 构建与验证

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
python3 tools/validate_data.py
```

这些命令运行仓库本地验证套件。本地测试不能被视为远端 CI 已通过的证据。

## 操作说明与项目地图

- [操作指南](02-Current-Source/v0.4.0/docs/controls.md)
- [Project Atlas](PROJECT_ATLAS.md)
- [文档](docs/)
- [贡献指南](CONTRIBUTING.md) · [许可证](LICENSE)

## 搜索关键词

原生 Linux 格斗游戏 · 战术格斗游戏原型 · C++20 游戏 · 确定性战斗模拟 · 回合战术规划 · 八步战斗系统 · X11 游戏开发
