# 原生 C++20 / Linux X11 / 格斗游戏

<p align="center"><strong>Potreby 是原生战术格斗游戏原型；角色阵容、战斗数据、精灵资源和动画契约均作为带版本的制作记录管理，而非装饰内容。</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · NATIVE FIGHTING GAME</sub></p>

## 1. 🜏 本体契约

当前目标平台为 Linux x86_64，使用 C++20 和 X11。构建与玩法依赖本地编译器、X11 环境和打包资源。原生游戏路径不需要云服务；这不代表跨平台或硬件无关。

## 2. ⚔️ 主权宣言

- 在阵容、战斗数据和资源清单中保持稳定 fighter ID。
- 验证每个精灵和资源路径。
- 将 60 Hz 视为模拟时序契约，而非所有显示器的 FPS 保证。
- 区分制作完成的动画与 placeholder/fallback 美术。
- 保留资源许可证和作者署名。

## 3. 🩸 血契规范

当前：29 名具名角色、原生 archive/library、战斗数据和精灵清单。15 格姿态图集对应新增的 15 名角色；最初的 14 名使用肖像图集和矢量回退。下一阶段：补齐动画覆盖、战斗验证和打包内容检查。Ω：形成确定性战斗运行时，并为每名角色验证动作和资源来源。

## 4. 🔮 Ω 阶段路线图

活动源代码位于 `02-Current-Source/v0.4.0`。使用 CMake 和目标 Linux 工具链构建。历史原型和集成目录不是活动运行时；不宣称 C89 自举链。

## 5. ⚙️ 自举链

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py

~~~sh
| 资源伪造 / 路径遍历 | 验证 manifest 路径、资源 ID 和打包目录。 | 验证范围仅覆盖已检查的 schema 和路径。 |
| 阵容 / 资源漂移 | 同步 fighter ID 和清单，并验证引用文件存在。 | 角色条目不等于动画完成。 |
| 夸大模拟时序 | 根据 60 Hz 契约测试确定性更新逻辑。 | 显示刷新率和实际 FPS 取决于主机。 |
| 第三方美术权利 | 保留来源、许可证和署名。 | 文件存在于仓库不代表有再分发权。 |
~~~

## 6. 🛡️ 威胁模型矩阵

| 威胁面 | 控制 / 响应 | 边界 |
|---|---|---|
运行活动源代码的 CMake 构建、CTest 和 `tools/validate_data.py`。检查游戏中真实资源是否成功加载。不宣称所有角色动画或玩法平衡均已覆盖。

## 7. 📐 一致性向量

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py

~~~sh
保留 fighter ID、资源路径、验证规则和原生诊断输出。不要将 asset-missing、schema-invalid、load-failed 和战斗运行时状态混为一类错误。
~~~

命令定义验证路径，并非通用通过率承诺。请针对精确 commit 查看 CI。

## 8. 🗣️ 错误方言

当前源码区分角色身份、战斗数据、sprite/pose 清单、motion-clip 契约和回退美术。60 Hz 是模拟契约，不是显示时间或硬件 ABI 保证。

保留角色 ID、资源路径、验证规则和原生诊断输出。不虚构数字化战斗错误注册表。

## 9. 🧬 ABI / 类型代数

Dark Architect / Arena Terminal：黑色战场、锐利白色字体、克制的信号红、高对比角色剪影和网格化角色库。美术风格不能掩盖动作资源尚未完成。

## 10. ⏳ 时间锚点

- Anchor date: **2026-12-28**
- Baseline commit: `b1ac57e97c40bd3679cf7871015afa784223fcaf18985512049b273a85f89485`
- Git tree object: `a1f631d6925b70f221bbefada0bf108c2425b2df7bc5f41e4e7ac4a9cfdb49ac`

Commit 和 Git tree ID 标识精确基线快照，是原生 Git 对象 ID，不是虚构的 SHA-3 摘要。

## 11. 🎭 美学原型

Potreby 可以使用经过审核的媒体流程资源，但仍是原生游戏目标。DIND production plan 和 Reaper 资源审计不能替代游戏运行时验证。

## 12. 🔄 生态共生

不把占位图描述成完整动画。不保证所有显示器都达到 60 Hz。没有证据不宣称支持 Linux/X11 以外的平台。不使用无权分发的美术。不将角色数量当作品质分数。

## 13. 🪦 反模式墓园

Apache License 2.0。保留 LICENSE、NOTICE 和作者署名。角色美术、字体、音乐、音效和其他第三方资源可能有单独许可证；再分发前核实权利。

## 14. 📜 许可证即契约

[精灵动画契约](02-Current-Source/v0.4.0/docs/SPRITE_ANIMATION.md) · [活动源代码](02-Current-Source/v0.4.0/) · [Reaper 动作资源审计](reaper-ops/motion_asset_audit.rpr) · [Project Atlas](PROJECT_ATLAS.html)

## 15. ✍️ 作者签名

仓库所有者 / 维护者标识：`Ivan-VHS`。本文不声明个人 GPG 指纹；请通过 GitHub 元数据验证提交签名。

**Maintainer seal:** Ivan-VHS · Potreby · Sovereign Edition 2027

---

<p align="center"><sub>Frame by frame. Asset by asset. No placeholder promoted to finished work.</sub></p>
