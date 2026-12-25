# Potreby — 2D 格斗游戏精灵运行时

<!-- README_LANGUAGE_SWITCHER -->
**语言：** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->

![Potreby — fighter sprite runtime architecture](docs/readme-preview/overview.svg)

> Architecture illustration, not a live game screenshot or approved sprite artwork.

## 项目概览

Potreby 是一个轻量、无外部依赖的运行时和内容契约，用于 15 名角色的街机风格 2D 格斗游戏。它提供逐帧动画播放、图集校验、基于输入缓冲区的连招识别，以及 Canvas 2D 适配器。

## 内容与运行时

- 15 个稳定的角色 ID：`fighter-01` 至 `fighter-15`。
- 每名角色需要 42 种动画状态，涵盖待机、移动、冲刺、跳跃、不同强度的手脚攻击、防御/招架、连招、终结技、倒地与起身、受击反应、挑衅、问候和随机姿势。
- 每名角色有 3 个连招定义；单个连招由 3–5 个输入组成，识别器支持 3–10 步输入序列。
- 核心模块：`SpriteAtlas`、`AnimationPlayer`、`ComboRecognizer` 和 `FighterRuntime`。
- 提供单元测试、命令行验证器，以及确定性的 PNG 图集打包工具。

## 美术状态与边界

`assets/concept/` 中的图片仅为概念参考，不是已批准的逐帧游戏素材。现有概念图包含不一致的细节，不应直接裁切成游戏帧。8K 图集清单在最终帧素材完成前有意保留空的矩形分配。15 个显示名称也是中性占位符，并非最终角色设定。

目标图集为 8192×8192 RGBA PNG；默认单元格为 128×192 px，间距 4 px，落地动作的枢轴位于底部中央。超出单元格的帧应增大单元格尺寸，不应拉伸图像。

## 检查

```bash
npm test
npm run check
npm run check:atlas
```

在最终素材分配完成前，`check:atlas` 报告缺少帧属于预期结果。使用已批准的透明 PNG 帧生成完整图集：

```bash
python tools/pack_atlas.py --require-all
```

## 集成说明

本仓库提供独立的集成层。与游戏本体连接仍需要游戏当前渲染器、输入系统和战斗逻辑的接口。参见 [集成接口](docs/INTEGRATION.md) 与 [美术质量检查](docs/ART_QA.md)。

本 README 不声称最终角色美术或生产级游戏图集已经完成。
