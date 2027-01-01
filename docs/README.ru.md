<div align="center">
<p align="center"><img src="docs/readme-preview/overview.svg" alt="Векторный обзор игрового проекта Potreby" width="100%" /></p>
<p align="center"><img src="POTREBY_Impact_03_Illidia_vs_Blob.gif" alt="Предпросмотр тактического боя Potreby" width="49%" /> <img src="design-system/native-views-2027/potreby-application-atlas.svg" alt="Атлас бойцов и игровых возможностей Potreby" width="49%" /></p>

# Potreby — тактический файтинг для Linux

**Спланируйте обмен ударами. Зафиксируйте восемь действий. Наблюдайте за детерминированным разрешением боя.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Core-C%2B%2B20-171717?style=for-the-badge" alt="C++20" />
<img src="https://img.shields.io/badge/Simulation-60_Hz-f0c94a?style=for-the-badge" alt="Симуляция 60 Гц" />
<img src="https://img.shields.io/badge/Combat-8--step_planning-171717?style=for-the-badge" alt="Планирование восьми действий" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Четыре языка" />
</div>

Potreby — нативный прототип файтинга для Linux, основанный на тактическом выборе, а не на управлении кнопками в реальном времени. Перед раундом обе стороны готовят упорядоченный план; после фиксации обоих планов обмен автоматически разрешается в детерминированной симуляции 60 Гц.

## Игровая механика и контент

- **Планирование раунда из восьми шагов:** каждая сторона задаёт ровно восемь ячеек; каждая ячейка — Hand, Foot или Guard.
- **Детерминированное разрешение:** раунд полностью проигрывается после фиксации обоих планов; ручное движение и атаки во время разрешения недоступны.
- **29 именованных бойцов** в текущем каталоге; зарезервированный 30-й слот не выбирается.
- **Девять арен** и версионируемые данные бойцов, арен и ресурсов.
- **Геометрия боя:** контакты hitbox, hurtbox и pushbox, блок, hitstop, stun, clash и trade.
- **Неоднородное визуальное покрытие:** для 15 новых бойцов есть материалы pose atlas; исходные 14 используют портретные атласы и векторные/процедурные резервные варианты, пока продолжается работа над анимацией.

## Цикл раунда

Выбрать бойца и арену → подготовить восемь ячеек Hand / Foot / Guard → зафиксировать оба плана → разрешить обмен → изучить результат.

## Сборка и проверка

В Ubuntu/Debian установите зависимости хоста:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libpng-dev
```

Клонирование и запуск проекта:

```bash
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby
bash run-potreby.sh
```

Сборка и запуск проверок:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
reaper reaper/tools/validate_project_data.rpr
reaper reaper/tools/validate_asset_manifests.rpr
```

## Управление и карта проекта

- [Руководство по управлению](02-Current-Source/v0.4.0/docs/controls.md)
- [Текущий статус реализации](02-Current-Source/v0.4.0/docs/status.md)
- [Контрольный список готовности к производству](docs/PRODUCTION_READINESS_2027-01-01.md)
- [Project Atlas](PROJECT_ATLAS.md)
- [Документация](docs/)

## Границы и зрелость

Potreby — прототип с явно обозначенными границами реализации. Наличие каталога бойцов, атласов, планирования боя и симуляции не означает, что анимации всех бойцов, визуальные эффекты или производственные функции завершены. Оценивайте текущее состояние по документам реализации и готовности к выпуску.

## Ведущий проекта

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [Участие в разработке](CONTRIBUTING.md) · [Лицензия](LICENSE)
