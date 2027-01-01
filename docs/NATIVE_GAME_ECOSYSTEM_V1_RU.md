# Potreby — нативная технологическая экосистема v1

**Назначение:** свести уже существующие игровые подсистемы в одну нативную архитектуру и дать проверенный каталог из 50 свободно реализуемых языков. Это не разрешение тащить 50 виртуальных машин в исполняемый файл.

## Решение по архитектуре

Potreby остаётся собственной нативной игрой, а не переносится на чужой движок и не превращается в набор микропроектов.

- **C++20 — единственный авторитетный runtime игры.** Он владеет состоянием матча, roster/arena registry, планом из восьми ячеек, hitbox/hurtbox, фиксированными тиками, воспроизведением и результатом.
- **Reaper — существующий DSL проекта** для описания тактик, адаптивных правил и orchestration. Его не дублировать новым Lua/Python/JS-движком. Все решения Reaper проходят через типизированные игровые команды и проверку C++-ядра.
- **C11/C ABI — только узкие границы совместимости**, когда нужно подключить уже существующую нативную библиотеку. Не создавать вторую реализацию combat core на C.
- **Python — только offline/build tooling:** подготовка атласов, валидация данных, анализ матчей и обучение/экспорт моделей. Игровой .exe/ELF не должен требовать Python.
- **C# — только уже существующая presentation-contract/conformance линия.** Не заводить вторую симуляцию и не делать managed runtime обязательным для игры.
- **HTML/CSS/JavaScript не входят в игровой UI/runtime.** Старые веб-поверхности остаются материалом миграции, а не новой точкой исполнения.

## Каталог 50 языков

Все перечисленные языки имеют свободные реализации компиляторов или интерпретаторов. Лицензия относится к конкретной реализации и её зависимостям, а не автоматически к названию языка. Перед включением любой реализации в поставку нужно зафиксировать точный проект, версию, SPDX-лицензию и SBOM. Наличие в каталоге не означает, что компилятор установлен или что язык включён в Potreby.

### Нативные и системные — 16

| № | Язык | Свободная реализация | Роль-кандидат |
|---:|---|---|---|
| 1 | C | GCC / Clang | узкий C ABI и совместимость |
| 2 | C++ | GCC / Clang (LLVM) / MinGW-w64 | основной runtime; C++20 |
| 3 | Objective-C | Clang / GCC | только возможный Apple host |
| 4 | Rust | rustc / Cargo | изолированные нативные адаптеры при доказанной пользе |
| 5 | Zig | Zig compiler | отдельные низкоуровневые утилиты/кросс-сборка |
| 6 | Swift | swiftc | только Apple-specific инструменты |
| 7 | Go | Go toolchain | standalone release/dev tools |
| 8 | C# | .NET SDK | текущие контракты и conformance, не combat core |
| 9 | F# | .NET SDK | offline-анализ |
| 10 | Java | OpenJDK | вспомогательные offline-инструменты |
| 11 | Kotlin | Kotlin compiler | вспомогательные инструменты |
| 12 | D | LDC / GDC | исследовательские нативные утилиты |
| 13 | Nim | Nim compiler | offline asset/build tools |
| 14 | Odin | Odin compiler | прототипы производительных нативных утилит |
| 15 | Fortran | GNU Fortran | численные эксперименты |
| 16 | Ada | GNAT | эксперименты с проверяемыми инструментами |

### AI, данные и численные модели — 7

| № | Язык | Свободная реализация | Роль-кандидат |
|---:|---|---|---|
| 17 | Python | CPython | обучение, экспорт моделей и offline tooling |
| 18 | Julia | Julia | численные эксперименты и анализ |
| 19 | R | GNU R | балансировка и статистика |
| 20 | Haskell | GHC | формальные модели и offline simulation |
| 21 | OCaml | OCaml compiler | схемы и инструменты данных |
| 22 | Scala | Scala 3 | offline data processing |
| 23 | Futhark | Futhark compiler | исследовательские параллельные ядра |

### Игровые правила, скрипты и автоматизация — 20

| № | Язык | Свободная реализация | Роль-кандидат |
|---:|---|---|---|
| 24 | Lua | Lua / LuaJIT | только возможные sandboxed mods в будущем |
| 25 | Ruby | CRuby | документация/release tooling |
| 26 | JavaScript | V8 / QuickJS | только dev tooling, не runtime/UI |
| 27 | TypeScript | TypeScript compiler | только dev tooling, не runtime/UI |
| 28 | PHP | PHP | внешние web-инструменты, не игра |
| 29 | Perl | Perl | legacy text processing |
| 30 | Tcl | Tcl | тестовые и toolchain-эксперименты |
| 31 | Bash | GNU Bash | тонкие launch/dev scripts |
| 32 | PowerShell | PowerShell | Windows build/release scripts |
| 33 | Elixir | Elixir / BEAM | offline orchestration research |
| 34 | Erlang | Erlang/OTP | concurrency research |
| 35 | Clojure | Clojure | offline rules/data experiments |
| 36 | Common Lisp | SBCL | AI/rules research |
| 37 | Scheme | GNU Guile | language tooling research |
| 38 | Racket | Racket | DSL prototypes and offline analysis |
| 39 | Prolog | SWI-Prolog | constraint/rule exploration for training tools |
| 40 | Smalltalk | Pharo | visual tooling experiments |
| 41 | Pascal | Free Pascal | legacy tool interoperability |
| 42 | COBOL | GnuCOBOL | каталог свободных компиляторов, без игровой роли |
| 43 | SQL | SQLite | локальные настройки, каталог и метаданные replay |

### Графика и compute — 7

| № | Язык | Свободная реализация | Роль-кандидат |
|---:|---|---|---|
| 44 | GLSL | glslang | шейдеры после выбора и проверки GPU renderer |
| 45 | HLSL | DirectX Shader Compiler (DXC) | только если выбран Direct3D backend |
| 46 | WGSL | Naga / Tint | исследовательская shader-ветка; не означает WebGPU runtime |
| 47 | OpenCL C | PoCL / совместимая OpenCL implementation | необязательные compute-эксперименты |
| 48 | ISPC | Intel ISPC | SIMD batch-kernels только после профилирования |
| 49 | Chapel | Chapel compiler | offline parallel-processing research |
| 50 | V | V compiler | отдельные инструменты, не runtime |

**Вне списка:** Reaper — проектный язык Potreby/DAK-экосистемы, уже присутствующий в исходниках. Он не подменяется новым DSL и не засчитывается как один из 50 сторонних языков.

## Поддерживающие свободные технологии

| Область | Выбор | Лицензия | Применение и граница |
|---|---|---|---|
| Окна, ввод, контроллеры | [SDL3](https://github.com/libsdl-org/SDL) | zlib | кандидат на единый native host-слой вместо разрозненных Win32/X11 деталей; только после parity-тестов |
| GPU renderer | [bgfx](https://github.com/bkaradzic/bgfx) | BSD-2-Clause | необязательный backend; не переписывать combat и не включать без измеримого выигрыша |
| Нейросетевой inference | [ONNX Runtime](https://github.com/microsoft/onnxruntime) | MIT | предпочтительный кандидат для небольшой локальной модели/тактического policy, CPU-first |
| Локальная языковая модель | [llama.cpp](https://github.com/ggml-org/llama.cpp) | MIT | отдельный worker для тренера/комментариев; не управляет боем |
| Компьютерное зрение | [OpenCV](https://github.com/opencv/opencv) | Apache-2.0 | offline-анализ кадров, atlas QA и reference comparison; не обязательная runtime-зависимость |
| Криптография | [libsodium](https://github.com/jedisct1/libsodium) | ISC | добавлять только для конкретной подписи replay/save или аутентификации локальных данных |
| Sprite editor | [Pixelorama](https://github.com/Orama-Interactive/Pixelorama) | MIT | предпочтительный свободный авторский инструмент |
| Sprite editor | [LibreSprite](https://github.com/LibreSprite/LibreSprite) | GPL-2.0-only | свободный authoring tool; не встраивать редактор в игру |
| Shader compiler | [glslang](https://github.com/KhronosGroup/glslang) | BSD-3-Clause | build-time GLSL/HLSL validation |
| SPIR-V tools | [SPIRV-Tools](https://github.com/KhronosGroup/SPIRV-Tools) | Apache-2.0 | использовать только вместе с реально выбранным Vulkan backend |
| Build generator | [CMake](https://github.com/Kitware/CMake) | BSD-3-Clause | уже используется; остаётся единой сборочной точкой |
| Build executor | [Ninja](https://github.com/ninja-build/ninja) | Apache-2.0 | необязательный быстрый executor под CMake |
| AI alternative | [OpenVINO](https://github.com/openvinotoolkit/openvino) | Apache-2.0 | альтернатива ONNX execution provider для поддерживаемого Intel-железа, не второй обязательный runtime |
| AI alternative | [ncnn](https://github.com/Tencent/ncnn) | BSD-3-Clause | альтернатива для узких/mobile targets, не desktop default |

Это каталог кандидатов, а не автоматическое включение 14 дополнительных библиотек. В конкретной сборке должен существовать один выбранный renderer path, одна inference implementation и один crypto implementation на каждую задачу. Ненужные зависимости не добавляются «на всякий случай».

## Как свести старое в новую нативную игру

### 1. Сохранить одну истину

- Оставить активным 02-Current-Source/v0.4.0; исторический Potreby/ и архивы не сливать в активный runtime.
- Не дублировать combat core в C#, Python, Reaper или GPU kernels.
- Сохранить 29 fighter IDs, зарезервированный 30-й слот, 8 action slots, Hand/Foot/Guard, фиксированные 60 simulation ticks/s, versioned manifests и fallback для отсутствующего кадра.
- Любой переход renderer/host обязан сохранить seeded replay parity до и после миграции.

### 2. AI и нейросеть — нативно и без власти над боем

1. Оставить существующий Reaper adaptive controller как детерминированную базовую стратегию.
2. Обучать небольшую policy-модель офлайн на синтетических/разрешённых матчах; Python/Julia не поставляются с игрой.
3. Экспортировать версионированный ONNX-файл с описанием входных признаков, диапазонов, seed policy, версии и контрольной суммы.
4. Загружать модель через optional in-process ONNX Runtime C/C++ adapter; CPU — обязательный fallback, GPU — только если локально доступен и проверен.
5. Запускать inference вне render thread и вне authoritative simulation step. Модель предлагает тактический профиль или восемь допустимых действий; C++ проверяет их и применяет как обычный input plan.
6. Если модель отсутствует, зависла, выдала NaN/неверные размеры или нарушила лимит времени, используется Reaper fallback.
7. llama.cpp — только для пояснений тренера и post-round commentary. Сгенерированный текст — данные, не игровые команды.

### 3. Vision, sprites и покадровая анимация

- Использовать OpenCV только в offline asset QA: проверка размеров, прозрачности, границ ячеек, дубликатов, missing frames и сравнений с reference.
- Авторить спрайты в Pixelorama/LibreSprite. В game build попадают только экспортированные PNG/JSON и лицензированные исходные материалы, не сам редактор.
- Сохранить существующие AnimationCatalog, AnimationPlayer, ProceduralAnimationMixer, atlas assembler и versioned sprite/animation manifests.
- Расширять fighter_animation_manifest.json по каждому fighter/clip: стабильный clip ID, упорядоченные кадры, cell rectangle, длительность в тиках 60 Hz, loop flag, transition metadata и source provenance.
- Для незаполненных клипов использовать текущие procedural/portrait/vector fallbacks. Не объявлять 29 бойцов полностью анимированными до проверки фактических кадров.
- Генератор атласов остаётся offline-инструментом; игра читает готовый атлас нативным кодом.

### 4. Crypto без ложных обещаний

Текущий deterministic replay digest полезен для сравнения одинаковых запусков, но не является криптографической подписью и не защищает от подмены. Сначала определить угрозу: случайная порча файла, неподписанная модификация или подлинность автора. Для целостности и подписи выбрать libsodium после дизайна ключей и тестов. Не использовать криптографию как замену серверной anti-cheat системе.

### 5. Сборка и поставка

- CMake остаётся единственным source of truth для host targets, библиотек, тестов и CPack.
- Ninja — только executor; не создавать параллельную систему сборки.
- Компиляторы C++20: MSVC на Windows и GCC/Clang на Linux; все targets используют общий warning policy.
- Не скачивать зависимости автоматически во время обычной сборки. Пакетирование должно включать лицензии, NOTICE, модельные метаданные и asset provenance.
- Каждый новый adapter выключен по умолчанию и включается отдельным CMake option только при наличии локальной зависимости и тестов.

## Порядок внедрения

| Этап | Работа | Готовность |
|---|---|---|
| P0 | Зафиксировать текущий baseline: сборка, CTest, asset audit, replay digest и roster manifest | чистый baseline с сохранёнными логами |
| P1 | Свести host/input/render boundaries к одному нативному интерфейсу; SDL3 оценивать как кандидат, а не объявлять внедрённым | parity Win32/Linux и controller tests |
| P2 | Укрепить atlas/animation manifests и offline QA; расширить реальные кадры для каждого fighter/clip | validator показывает фактическое покрытие, missing frames и fallback |
| P3 | Добавить optional in-process ONNX adapter поверх текущего AI boundary | тесты отключения модели, timeout, malformed output и deterministic replay |
| P4 | Подключить vision только к asset pipeline и авторским задачам | QA отчёт без runtime-зависимости OpenCV |
| P5 | Добавить libsodium только для выбранного сценария replay/save authenticity | threat model, key lifecycle, tamper tests |
| P6 | Провести renderer/inference/build profiling, затем выбрать одну реализацию на каждую роль | проверенная сборка Windows/Linux и SBOM |

## Что сознательно не делаем

- Не встраиваем 50 компиляторов, VM или интерпретаторов в game executable.
- Не создаём второй gameplay engine, AI engine, sprite runtime или build system.
- Не переносим игровой UI на HTML/CSS/JavaScript.
- Не включаем облачные AI API, обязательную сеть, платные модели или CUDA как обязательную зависимость.
- Не считаем FNV/обычный replay digest криптографической защитой.
- Не подключаем сразу SDL3 + bgfx + OpenGL + Vulkan + Direct3D как параллельные renderer paths.
- Не включаем Aseprite как свободный инструмент: официальные исходники/сборки Aseprite распространяются по EULA, тогда как LibreSprite публикуется под GPL-2.0. См. [лицензию Aseprite](https://github.com/aseprite/aseprite) и [LibreSprite](https://github.com/LibreSprite/LibreSprite).

## Источники и лицензии

- [SDL — zlib license](https://github.com/libsdl-org/SDL)
- [bgfx — BSD-2-Clause](https://github.com/bkaradzic/bgfx)
- [ONNX Runtime — MIT](https://github.com/microsoft/onnxruntime)
- [llama.cpp — MIT](https://github.com/ggml-org/llama.cpp)
- [OpenCV — Apache-2.0](https://github.com/opencv/opencv)
- [libsodium — ISC](https://github.com/jedisct1/libsodium)
- [Pixelorama — MIT](https://github.com/Orama-Interactive/Pixelorama)
- [LibreSprite — GPL-2.0](https://github.com/LibreSprite/LibreSprite)
- [CMake — BSD-3-Clause](https://github.com/Kitware/CMake)
- [GCC — свободная коллекция компиляторов с несколькими frontends](https://gcc.gnu.org/)
- [Khronos shader tools](https://www.vulkan.org/tools)

**Статус этого документа:** каталог и архитектурное решение. Наличие кандидата здесь не утверждает, что сторонняя библиотека уже собрана, включена в бинарник или прошла Potreby CI. Изменение runtime разрешается только отдельным кодовым изменением с тестами и подтверждённой сборкой.
