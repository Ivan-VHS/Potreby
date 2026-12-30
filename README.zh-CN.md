# Potreby：面向 Linux 的原生 C++20 格斗游戏

> 面向 Linux x86_64 和 X11 的开源 2D 格斗游戏原型，包含 29 名角色的阵容目录和确定性的回合制战斗模型。

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · **简体中文**

![Potreby 演示预览：Illidia 对战 Blob](POTREBY_Impact_03_Illidia_vs_Blob.gif)

## 功能

- 使用 C++20、CMake 和 X11 构建的原生 Linux 应用；无需云服务。
- 阵容目录包含 29 名有名角色。第 30 个阵容槽位已保留，不可选择。
- 新增的 15 名角色具有姿态图集素材；最初的 14 名角色在动画制作期间使用肖像图集和矢量/程序化备用画面。
- 每回合开始前，双方各自锁定恰好八个有序动作格；每格只能选择手部攻击、腿部攻击或防御。
- 双方锁定计划后，整回合会在确定性的 60 Hz 模拟中自动结算；结算期间不能手动移动或攻击。
- 角色数据、竞技场定义以及精灵和资源清单均与源代码一起进行版本管理。

## 项目状态

**原型阶段。** 仓库记录了 29 名有名角色，但这并不表示每名角色都已经拥有完整的逐帧动画。当前内容同时包含新增角色的姿态图集素材，以及原始角色阵容使用的肖像/矢量备用显示方案。动画完善、战斗参数调整和更全面的游戏验证仍在进行中。

当前目标平台为 Linux x86_64 和 X11。尚未声明支持 Windows 或 macOS。在线 PvP、回滚网络和观战模式均未作为已发布功能提供。

## 环境要求

- 配备 X11 图形会话的 Linux x86_64。
- C++20 编译器和 CMake 3.20 或更高版本。
- X11 和 libpng 开发包。
- 用于资源组装和项目数据验证的 Python 3。
- FFmpeg 中的 FFplay 是可选组件；可用于本地播放游戏音乐。

在 Debian 或 Ubuntu 上，可以这样安装构建依赖：

~~~bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libpng-dev python3
~~~

其他 Linux 发行版的包名称可能不同。

## 快速开始

~~~bash
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby
bash run-potreby.sh
~~~

启动脚本会配置 CMake 构建、编译原生游戏并运行生成的应用程序。运行游戏需要可用的 X11 显示环境。

## 构建与测试

配置并构建项目：

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
~~~

运行已注册的原生测试，并验证版本化项目数据：

~~~bash
ctest --test-dir build --output-on-failure --no-tests=error
python3 tools/validate_data.py
~~~

这些命令会运行仓库的本地验证套件。当前仓库没有 GitHub Actions 工作流；这里不声称存在远程 CI 通过结果。

## 操作说明

请参阅 [Potreby 0.4.0 操作指南](02-Current-Source/v0.4.0/docs/controls.md)，其中介绍菜单导航、角色与竞技场选择和八格行动计划。双方锁定计划后，战斗自动结算；过程中只保留暂停/继续操作。

## 项目结构

| 路径 | 用途 |
|---|---|
| 02-Current-Source/v0.4.0/ | 当前原生游戏源码、角色数据、资源和产品文档 |
| docs/ | 仓库架构与项目文档 |
| tests/ | 原生测试和项目级测试 |
| tools/ | 数据、资源和发布工具 |
| run-potreby.sh | 配置、构建并启动 Linux 应用程序 |

## 常见问题

### Potreby 能在 Windows 或 macOS 上运行吗？

仓库当前声明的目标平台是 Linux x86_64 和 X11。尚未声明支持 Windows 或 macOS。

### 游戏已经完成了吗？

没有。Potreby 仍处于原型阶段。角色表现、动画覆盖率、战斗平衡和游戏验证仍在开发中。

### 29 名角色都已经拥有完整动画了吗？

没有。阵容目录包含 29 个有名角色条目。新增的 15 名角色具有姿态图集素材；最初的 14 名角色使用肖像图集和矢量/程序化备用画面。角色出现在阵容目录中，并不代表其完整动画集已经完成。

## 参与贡献

请参阅 [CONTRIBUTING.md](CONTRIBUTING.md)。安全问题请按照 [SECURITY.md](SECURITY.md) 中的说明报告。

## 许可证

Potreby 使用 [Apache License 2.0](LICENSE) 发布。角色美术、字体、音乐、音效和其他第三方资源可能适用单独的权利或许可条款；重新分发前请确认相关授权。
