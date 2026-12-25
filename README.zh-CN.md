# Potreby — 原生战术格斗游戏原型

<!-- README_LANGUAGE_SWITCHER -->
**语言：** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->

![Potreby — 原生格斗游戏架构与发行流程预览](docs/readme-preview/overview.svg)

Potreby 是一个原生战术格斗游戏原型。默认产品目标是 `02-Current-Source/v0.4.0/` 中的 C++20/X11 应用；根目录 CMake 工程负责构建该目标，并打包最小化的 Linux x86_64 runtime。

仓库还保留版本化的战斗/数据参考、Reaper 源码契约、DAK 集成材料、表现层参考，以及位于 `Potreby/` 的历史 C++20 核心原型（版本 0.1.0）。这些层具有不同的成熟度和运行边界：文件或 manifest 存在，并不意味着它会进入实际发布的可执行文件。

## 构建与测试

**依赖：** CMake 3.20+、C++20 编译器、X11 开发头文件、libpng 开发头文件，以及用于完整质量测试套件的 Python 3。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
```

直接运行数据和集成契约检查：

```sh
python tools/validate_data.py
python tools/validate_assets.py \
  --sprite-manifest Manifests/sprite-atlas-manifest.v1.json \
  --audio-manifest Manifests/audio-source-library.v1.json \
  --layer-manifest Manifests/presentation-layers.v1.json \
  --moveset Manifests/default-moveset.v1.json \
  --asset-root .
python tools/validate_ecosystem_calibration.py
python tools/repository_audit.py --check
```

已注册的 Python CTest 门禁覆盖 release bundle verifier、源码/版本校准、跨仓库策略 manifest 和仓库卫生工具。CI 会安装 Python，并在测试套件为空时失败。

## 发布包

受支持的发布产物为 `Potreby-<version>-Linux-x86_64.tar.gz`。归档使用相对于包根目录的 `bin/` 与 `share/` 布局，使现有安装器无需解开额外的版本包装目录即可验证和安装。

包中只包含可执行文件、本 README 和项目许可证。历史或候选媒体不会自动打包；只有在其来源和再分发权利逐项获批后才可包含。

发布构建会执行 native build 与 CTest，验证项目数据/素材和八仓库校准 manifest，在 Xvfb 下 smoke-test X11 窗口，生成 TGZ，检查包内 CLI，将包内文档与源码 checkout 对比，验证 ELF64 little-endian x86_64 身份及二进制逐字节一致性，最后写入 `RELEASE-MANIFEST.json` 和 `SHA256SUMS`。

```sh
python tools/release_quality.py version
cmake --build build --target package
```

带标签发布要求精确匹配源码版本（`v<version>`），并在附加到 GitHub Release 前再次验证下载的 release assets。

## 项目边界与成熟度

- **原生产品：** C++20/X11，Linux x86_64 发布目标，60 Hz 战斗模拟契约。
- **Reaper：** 规范源码契约与参考测试控制面；没有 parity 证据时，它不会替代当前 C++ host。
- **DAK：** 操作系统和桌面归 DAK 负责。Potreby adapter contract 不代表已通过 DAK desktop certification。
- **Pytyliki、OPlague、Kaskad、SAM 与 Kungen：** 提供经审阅的工程、验证、证据与文档模式，不是游戏运行时依赖。
- **VentuSample：** 继续拥有音频制作与 DSP。Potreby 不嵌入音频制作子系统。
- **美术与媒体：** 归档/候选素材不会自动随包发布。素材存在不等于拥有再分发权，也不证明动画已完整。
- **当前不声明：** 在线 PvP、rollback、Windows/macOS 构建以及 DAK 原生启动。

架构、证据边界和固定版本的同级仓库审计见 `docs/REPOSITORY_PROFILE.md`、`docs/REPO_MAP.md`、`docs/RELEASE_ENGINEERING_V1.md` 和 `docs/ECOSYSTEM_CALIBRATION_V1.md`。

历史 `Potreby/` 0.1.0 核心仍是独立的 CMake 工程。CI 会单独构建和测试它；它没有链接到当前 0.4.0 游戏，也不包含在根目录 CPack 包中。根目录的 `include/`、`src/` 和 `tests/` 保留为研究材料，不属于默认根构建图。

## 安装已发布的版本

在 Linux x86_64 上，从仓库根目录运行用户态 release installer：

```sh
python tools/install_potreby.py
```

安装器会选择同时包含 Linux x86_64 TGZ 和 `SHA256SUMS` 的最新稳定版本，验证归档摘要和精确的最小包目录结构，并将版本激活到 `~/.local/opt/potreby/`。当 launcher 路径可用时，会创建 `~/.local/bin/potreby`。用户数据保留在版本化应用目录之外。

包含 preview release：`python tools/install_potreby.py --include-prereleases`。选择精确 tag：`python tools/install_potreby.py --release v0.4.0`。安装器不会编译源码；如果没有兼容的已发布资产，会给出明确提示并指向 Releases 页面。
