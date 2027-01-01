<div align="center">
<p align="center"><img src="docs/readme-preview/overview.svg" alt="Векторний огляд ігрового проєкту Potreby" width="100%" /></p>
<p align="center"><img src="POTREBY_Impact_03_Illidia_vs_Blob.gif" alt="Попередній перегляд тактичного бою Potreby" width="49%" /> <img src="design-system/native-views-2027/potreby-application-atlas.svg" alt="Атлас бійців та ігрових можливостей Potreby" width="49%" /></p>

# Potreby — тактичний файтинг для Linux

**Сплануйте обмін ударами. Зафіксуйте вісім дій. Перегляньте детерміноване розв’язання бою.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Core-C%2B%2B20-171717?style=for-the-badge" alt="C++20" />
<img src="https://img.shields.io/badge/Simulation-60_Hz-f0c94a?style=for-the-badge" alt="Симуляція 60 Гц" />
<img src="https://img.shields.io/badge/Combat-8--step_planning-171717?style=for-the-badge" alt="Планування восьми дій" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Чотири мови" />
</div>

Potreby — нативний прототип файтингу для Linux, побудований навколо тактичного вибору, а не керування кнопками в реальному часі. Перед раундом обидві сторони готують упорядкований план; після фіксації обох планів обмін автоматично розв’язується в детермінованій симуляції 60 Гц.

## Ігрова механіка та контент

- **Планування раунду з восьми кроків:** кожна сторона задає рівно вісім комірок; кожна комірка — Hand, Foot або Guard.
- **Детерміноване розв’язання:** раунд повністю відтворюється після фіксації обох планів; ручне переміщення й атаки під час розв’язання недоступні.
- **29 іменованих бійців** у поточному каталозі; зарезервований 30-й слот недоступний для вибору.
- **Дев’ять арен** і версійовані дані бійців, арен та ресурсів.
- **Геометрія бою:** контакти hitbox, hurtbox і pushbox, блок, hitstop, stun, clash і trade.
- **Змішане візуальне покриття:** для 15 доданих бійців є матеріали pose atlas; початкові 14 використовують портретні атласи та векторні/процедурні резервні варіанти, поки триває робота над анімацією.

## Цикл раунду

Обрати бійця й арену → підготувати вісім комірок Hand / Foot / Guard → зафіксувати обидва плани → розв’язати обмін → переглянути результат.

## Збирання та перевірка

В Ubuntu/Debian встановіть залежності хоста:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libpng-dev
```

Клонування та запуск проєкту:

```bash
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby
bash run-potreby.sh
```

Збирання та запуск перевірок:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
reaper reaper/tools/validate_project_data.rpr
reaper reaper/tools/validate_asset_manifests.rpr
```

## Керування та мапа проєкту

- [Посібник із керування](02-Current-Source/v0.4.0/docs/controls.md)
- [Поточний стан реалізації](02-Current-Source/v0.4.0/docs/status.md)
- [Контрольний список готовності до виробництва](docs/PRODUCTION_READINESS_2027-01-01.md)
- [Project Atlas](PROJECT_ATLAS.md)
- [Документація](docs/)

## Межі та зрілість

Potreby — прототип із чітко визначеними межами реалізації. Наявність каталогу бійців, атласів, планування бою та симуляції не означає, що анімації всіх бійців, візуальні ефекти або виробничі функції завершені. Поточний стан потрібно оцінювати за документами реалізації та готовності до випуску.

## Керівник проєкту

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [Участь у розробці](CONTRIBUTING.md) · [Ліцензія](LICENSE)
