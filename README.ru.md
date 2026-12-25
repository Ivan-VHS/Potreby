# Potreby — нативный прототип тактического файтинга

<!-- README_LANGUAGE_SWITCHER -->
**Языки:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->

![Potreby — архитектура нативной игры и поток выпуска](docs/readme-preview/overview.svg)

Potreby — нативный прототип тактического файтинга. Целевая версия продукта по умолчанию — приложение C++20/X11 в `02-Current-Source/v0.4.0/`; корневой CMake-проект собирает эту цель и упаковывает минимальный Linux x86_64 runtime.

Репозиторий также сохраняет версионированные combat/data references, исходные контракты Reaper, материалы интеграции DAK, presentation references и исторический C++20 core prototype в `Potreby/` (версия 0.1.0). У этих слоёв разная зрелость и разные runtime boundaries: наличие файла или manifest не означает, что он входит в поставляемый executable.

## Сборка и тесты

**Требования:** CMake 3.20+, C++20 compiler, X11 development headers, libpng development headers и Python 3 для полного набора quality checks.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
```

Прямой запуск проверок данных и интеграционных контрактов:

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

Зарегистрированные Python CTest gates проверяют release-bundle verifier, source/version calibration, межрепозиторный policy manifest и repository-hygiene helpers. CI устанавливает Python и завершает проверку ошибкой, если тестовый набор пуст.

## Release package

Поддерживаемый release artifact: `Potreby-<version>-Linux-x86_64.tar.gz`. Архив использует root-relative структуру `bin/` и `share/`, чтобы существующий installer мог проверить и установить пакет без дополнительной version-wrapper директории.

Пакет содержит только executable, этот README и лицензию проекта. Исторические или кандидатные media assets не включаются автоматически: для этого должны быть отдельно проверены их происхождение и права на распространение.

Release build выполняет native build и CTest, проверяет project data/assets и восьмирепозиторный calibration manifest, запускает smoke-test X11 окна под Xvfb, создаёт TGZ, проверяет упакованный CLI, сравнивает package documentation с source checkout, проверяет ELF64 little-endian x86_64 identity и побайтовое совпадение бинарного файла, затем записывает `RELEASE-MANIFEST.json` и `SHA256SUMS`.

```sh
python tools/release_quality.py version
cmake --build build --target package
```

Публикация с тегом требует точного совпадения source version (`v<version>`) и повторной проверки загруженных release assets перед добавлением в GitHub Release.

## Границы проекта и зрелость

- **Нативный продукт:** C++20/X11, Linux x86_64 release target, контракт боевой симуляции 60 Hz.
- **Reaper:** канонический source-contract и reference-test plane; он не заменяет активный C++ host без доказательств parity.
- **DAK:** владение ОС и desktop остаётся у DAK. Контракт адаптера Potreby не является сертификацией DAK desktop.
- **Pytyliki, OPlague, Kaskad, SAM и Kungen:** предоставляют проверенные инженерные, validation, evidence и documentation patterns, но не являются runtime dependencies игры.
- **VentuSample:** сохраняет владение аудиопроизводством и DSP. Potreby не встраивает аудиопродакшн-подсистему.
- **Арт и медиа:** архивные/кандидатные assets не включаются в поставку автоматически. Наличие файла не подтверждает права на распространение или завершённость анимации.
- **Сейчас не заявлены:** online PvP, rollback, сборки Windows/macOS и нативный запуск через DAK.

Архитектура, границы evidence и закреплённый аудит соседних репозиториев описаны в `docs/REPOSITORY_PROFILE.md`, `docs/REPO_MAP.md`, `docs/RELEASE_ENGINEERING_V1.md` и `docs/ECOSYSTEM_CALIBRATION_V1.md`.

Историческое ядро `Potreby/` версии 0.1.0 остаётся отдельным CMake-проектом. CI собирает и тестирует его независимо; оно не связано с активной игрой 0.4.0 и не входит в корневой CPack package. Корневые `include/`, `src/` и `tests/` сохранены как исследовательские материалы и не входят в граф сборки по умолчанию.

## Установка опубликованного релиза

На Linux x86_64 запусти user-space release installer из корня репозитория:

```sh
python tools/install_potreby.py
```

Установщик выбирает последний стабильный релиз, содержащий одновременно Linux x86_64 TGZ и `SHA256SUMS`, проверяет digest архива и точную минимальную структуру пакета, затем активирует версию в `~/.local/opt/potreby/`. Если путь launcher доступен, создаётся `~/.local/bin/potreby`. Пользовательские данные остаются вне каталога версионированного приложения.

Чтобы включить preview releases: `python tools/install_potreby.py --include-prereleases`. Чтобы выбрать точный tag: `python tools/install_potreby.py --release v0.4.0`. Установщик не компилирует исходники; если совместимый release asset ещё не опубликован, он завершится с понятным сообщением и ссылкой на Releases.
