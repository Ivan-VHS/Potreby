# Potreby

<p align="center"><strong>具有 29 名角色阵容文档的原生战术格斗游戏原型。</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md)</p>

<p align="center"><img src="in_game_character_archive.png" alt="Potreby in-game character archive preview" width="100%"></p>

[Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/Potreby@main/PROJECT_ATLAS.html) · [Manifest](project-atlas/atlas.json) · [Atlas builder](tools/project_atlas.py)

## 项目概览

Potreby 是面向 Linux x86_64 的 C++20/X11 格斗游戏项目。当前产品位于 `02-Current-Source/v0.4.0`；早期原型和集成材料保持独立，以免将当前可玩路径与历史实验混淆。仓库管理角色数据、精灵资源、动画契约、验证工具和可复现构建检查。

## 活动构建包含哪些内容

- 29 名角色阵容以及原生 Character Archive / Atlas Library。
- 带版本的战斗数据、精灵清单和资源验证。
- 文档化的 60 Hz 战斗模拟契约。
- 原生 Linux/X11 构建配置和发布质量检查。
- 当前源代码、历史原型和集成资源分别记录。

## 推荐开发循环

从 `02-Current-Source/v0.4.0` 中的活动源代码树开始。启用测试配置 CMake，编译原生目标，运行 CTest，并执行数据验证器。修改角色时，应同时更新规范角色/数据记录以及相关精灵或动画清单。检查资源标识符是否稳定，以及打包后的目录结构能否解析预期资源。

1. 打开活动源代码树，而不是历史原型。
2. 启用测试进行构建，并运行完整验证流程。
3. 同时更新角色数据和资源清单。
4. 验证打包目录中资源能否正确解析。

## 架构与运行时契约

当前游戏使用 C++20 和 X11，目标平台为 Linux x86_64。战斗数据和精灵清单采用版本管理，使游戏与验证工具能够对角色身份和资源引用达成一致。文档化的 60 Hz 模拟契约是确定性游戏逻辑的时间目标，并不保证每种显示器、GPU 或主机都具有固定帧率。历史原型和集成目录不等同于当前活动产品。

## 构建与测试

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
~~~

## 资源验证

将游戏数据和视觉资源视为相互关联但彼此独立的交付物。验证 JSON/schema 变更、稳定的角色标识符、引用文件、尺寸、透明度、动画帧数和回退行为。从干净的 checkout 运行构建和数据验证器。角色档案截图只能证明界面预览已生成，不能证明动画、碰撞、平衡或完整玩法覆盖。

可复现的问题报告应包含活动源代码路径、commit、编译器、CMake 版本、Linux 发行版、X11 环境和确切的测试输出。对于视觉缺陷，请附上最小截图或资源引用，并说明预期和实际结果。性能观察应与模拟器实测行为分开记录。

## 成熟度与限制

当前状态文档记录了 29 名具名角色。透明的 15 格战斗姿态图集对应新增的 15 名角色；最初的 14 名角色使用肖像图集和矢量回退资源。Atlas Library 提供美术来源和动作片段契约，但并非所有动画片段都已制作完成。在真实资源和游戏内行为验证之前，不能把角色条目、精灵占位图或动作契约描述成完整的动画角色。

仅使用项目拥有分发权的资源。保护原创美术、授权字体、音频文件和第三方 SDK 材料。不要把占位内容描述成完成的角色，也不要暗示每个阵容角色都拥有完整动画。新增战斗数据时，应保持 schema 兼容，或明确记录迁移过程。

## 参与贡献

除非明确处理历史分支，否则应围绕活动产品 `v0.4.0` 进行修改。提交问题时提供可复现案例、Linux 发行版/工具链信息、构建输出和验证器结果。新增数据字段和资源引用时应添加验证。遵守资源许可证和作者署名；未经授权不要导入精灵、音频、字体或角色设计。不要提交构建目录或私人资源。

## 文档

[精灵动画契约](02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md) · [活动源代码](02-Current-Source/v0.4.0/) · [Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/Potreby@main/PROJECT_ATLAS.html) · [Reaper 动作资源审计](reaper-ops/motion_asset_audit.rpr) · [发行版本](https://github.com/Ivan-VHS/Potreby/releases) · [许可证](LICENSE) · [许可与协作](LICENSING_AND_COLLABORATION.md)

---

<p align="center"><sub>Potreby · Native C++20 / Linux X11 · Fighting-game prototype · Four languages</sub></p>
