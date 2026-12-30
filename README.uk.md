# Potreby — нативний прототип тактичного файтингу

<!-- README_LANGUAGE_SWITCHER -->
**Мови:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->

![Potreby — архітектура нативної гри та процес випуску](docs/readme-preview/overview.svg)

Potreby — нативний прототип тактичного файтингу. Цільовий продукт за замовчуванням — застосунок C++20/X11 у `02-Current-Source/v0.4.0/`; кореневий CMake-проєкт збирає цю ціль і пакує мінімальний Linux x86_64 runtime.

Репозиторій також зберігає версіоновані combat/data references, вихідні контракти Reaper, матеріали інтеграції DAK, presentation references та історичний C++20 core prototype у `Potreby/` (версія 0.1.0). Ці шари мають різну зрілість і різні runtime boundaries: наявність файлу чи manifest не означає, що він входить до поставленого executable.

## Збирання та тести

**Вимоги:** CMake 3.20+, C++20 compiler, X11 development headers, libpng development headers і Python 3 для повного набору quality checks.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
```

Прямий запуск перевірок даних та інтеграційних контрактів:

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

Зареєстровані Python CTest gates охоплюють release-bundle verifier, source/version calibration, міжрепозиторний policy manifest і repository-hygiene helpers. CI встановлює Python і завершує перевірку помилкою, якщо тестовий набір порожній.

## Release package

Підтримуваний release artifact: `Potreby-<version>-Linux-x86_64.tar.gz`. Архів використовує root-relative структуру `bin/` і `share/`, щоб наявний installer міг перевірити й встановити пакет без додаткової version-wrapper теки.

Пакет містить лише executable, цей README та ліцензію проєкту. Історичні або кандидатні media assets не включаються автоматично: для цього окремо перевіряються їхнє походження та права на розповсюдження.

Release build виконує native build і CTest, перевіряє project data/assets та восьмирепозиторний calibration manifest, запускає smoke-test X11 вікна під Xvfb, створює TGZ, перевіряє CLI всередині пакета, порівнює package documentation із source checkout, перевіряє ELF64 little-endian x86_64 identity та побайтовий збіг binary, після чого записує `RELEASE-MANIFEST.json` і `SHA256SUMS`.

```sh
python tools/release_quality.py version
cmake --build build --target package
```

Публікація з тегом потребує точного збігу source version (`v<version>`) і повторної перевірки завантажених release assets перед додаванням до GitHub Release.

## Межі проєкту та зрілість

- **Нативний продукт:** C++20/X11, Linux x86_64 release target, контракт бойової симуляції 60 Hz.
- **Reaper:** канонічний source-contract і reference-test plane; він не замінює активний C++ host без доказів parity.
- **DAK:** володіння ОС і desktop залишається в DAK. Контракт адаптера Potreby не є сертифікацією DAK desktop.
- **Pytyliki, OPlague, Kaskad, SAM і Kungen:** надають перевірені engineering, validation, evidence та documentation patterns, але не є runtime dependencies гри.
- **VentuSample:** зберігає володіння аудіовиробництвом і DSP. Potreby не вбудовує аудіопродакшн-підсистему.
- **Арт і медіа:** архівні/кандидатні assets не входять до поставки автоматично. Наявність файлу не підтверджує права на розповсюдження чи повноту анімації.
- **Наразі не заявлено:** online PvP, rollback, збірки Windows/macOS та нативний запуск через DAK.

Архітектура, межі evidence та закріплений аудит суміжних репозиторіїв описані в `docs/REPOSITORY_PROFILE.md`, `docs/REPO_MAP.md`, `docs/RELEASE_ENGINEERING_V1.md` і `docs/ECOSYSTEM_CALIBRATION_V1.md`.

Історичне ядро `Potreby/` версії 0.1.0 залишається окремим CMake-проєктом. CI збирає й тестує його незалежно; воно не пов'язане з активною грою 0.4.0 і не входить до кореневого CPack package. Кореневі `include/`, `src/` і `tests/` збережені як дослідницькі матеріали й не входять до стандартного графа кореневого збирання.

## Встановлення опублікованого релізу

На Linux x86_64 запусти user-space release installer із кореня репозиторію:

```sh
python tools/install_potreby.py
```

Інсталятор обирає останній стабільний реліз, що містить і Linux x86_64 TGZ, і `SHA256SUMS`, перевіряє digest архіву та точну мінімальну структуру пакета, після чого активує версію в `~/.local/opt/potreby/`. Якщо шлях launcher доступний, створюється `~/.local/bin/potreby`. Користувацькі дані залишаються поза каталогом версіонованого застосунку.

Щоб додати preview releases: `python tools/install_potreby.py --include-prereleases`. Щоб вибрати точний tag: `python tools/install_potreby.py --release v0.4.0`. Інсталятор не компілює вихідний код; якщо сумісний release asset ще не опубліковано, він завершується з чітким повідомленням і посиланням на Releases.
