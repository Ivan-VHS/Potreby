# Potreby — файтинг для DAK

**Активная версия:** 0.4.0. Корневой CMake собирает один игровой исполняемый файл — `potreby` из `02-Current-Source/v0.4.0/`.

## Что представляет собой игра

Это тактический файтинг: игрок выбирает бойца, планирует последовательность из десяти команд, после чего игра разрешает бой в восьми ячейках. Выбрана одна рабочая игровая модель; Reaper real-time материалы остаются отдельным инженерным прототипом и не собираются как вторая игра.

В native host реализованы:

- Arcade / прохождение против адаптивного CPU;
- локальный Versus для двух игроков;
- Training и Gallery;
- 14 именных бойцов и 9 арен в ветке 0.4.0;
- сигнатурные и comeback-приёмы, блок, уклонение, Fake-Out, Just Guard, anti-spam и wall-splat;
- локальная статистика побед/поражений и лог последнего матча.

Это рабочий тактический прототип, а не заявление о финальной анимации, сетевом PvP, rollback или сертифицированной интеграции с DAK.

## Сборка в Linux

Нужны CMake 3.20+, C++20, X11 development files и libpng.

```sh
sudo apt-get update
sudo apt-get install -y build-essential cmake libx11-dev libpng-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/bin/potreby --self-test
```

Для запуска окна требуется графический X11-сеанс:

```sh
./build/bin/potreby
```

GitHub Actions после успешных тестов загружает raw executable и TGZ-пакет в артефакты workflow на 90 дней. Целевая сборка текущего native host — Linux x86_64; Windows/macOS и DAK desktop здесь не заявлены.

## Состав репозитория

- `02-Current-Source/v0.4.0/` — единственная активная игра и её native self-tests.
- `01-Product-Canon/` — канон, решения и provenance.
- `03-DAK-Integration/` — контракты адаптера, требующие исходное дерево DAK.
- `Art/`, `Manifests/`, `2026-12-22-23/`, `Project-Source-Snapshots/` — сохранённые исходные материалы и исторические версии.
- Корневые `src/`, `include/`, `tests/`, `tools/` — прежняя deterministic runtime/replay исследовательская основа, не отдельная игровая сборка.

Старые архивы сохранены для истории, но не подключены к активному CMake build. Непроверенные исполняемые файлы удалены из каталога сборок.

## Контент и лицензии

В пакет попадают исполняемый файл, README и Apache License 2.0. Исторический portrait atlas и другие медиа не включаются, пока не завершена отдельная проверка прав на распространение каждого ассета. В исходном checkout доступен локальный атлас; автономный пакет использует встроенные монограммы и не зависит от архивной графики.
