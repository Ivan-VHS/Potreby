# Potreby — фактический статус продукта и инженерный план

Дата среза: **2027-01-01**  
Классификация: **pre-production prototype**. Это не готовый коммерческий релиз.

## Канонический игровой цикл

Potreby — тактический процедурный 2D-файтинг. Это не обычный real-time fighter: перед раундом каждый игрок фиксирует последовательность из ровно восьми упорядоченных ячеек. В каждой ячейке допустимо только одно действие:

- **Hand** — атака рукой.
- **Foot** — атака ногой.
- **Guard** — защита.

После фиксации обоих планов весь раунд автоматически разрешается детерминированным боевым ядром на целочисленных тиках 60 Гц. Ячейка длится 5–15 секунд и включает 15 процедурных фаз. Внутри C++ runtime рассчитываются перемещение, прыжки, startup/active/recovery, hitbox/hurtbox, блоки, контратаки, комбо, hitstop, оглушение, отбрасывание, wall-splat и исход раунда. Не заменять планирование обычным набором кнопок и ручным управлением во время разрешения.

## Текущая реализация

- Активный продуктовый исходник: **02-Current-Source/v0.4.0**.
- Общее боевое ядро: C++20, **source/procedural_combat.cpp**, фиксированный шаг 60 Гц.
- Нативные host-контуры: Linux x86_64/X11 и Windows 10/11 x64/Win32-GDI+. Они используют общее боевое ядро; наличие исходного host не равнозначно подтверждённому релизному пакету.
- Linux entrypoint: **source/main.cpp**; Windows entrypoint: **source/windows_main.cpp**.
- Данные ростера и арен: **data/fighters.v1.json**, **data/arenas.v1.json**, манифест ростера и библиотека движений.
- Режимы текущего native host: Arcade/story, локальный Versus, Training и Gallery/Archive.
- CPU уже способен формировать адаптивный план из восьми действий. Это не LimboAI и не LLM.
- Включаемый флагом AI Assistant — отдельный опциональный клиент внешних провайдеров; он не является обязательной зависимостью игры и не должен управлять авторитетными боевыми тиками.

## Ростер и визуальная готовность

- 29 именованных бойцов; 30-й слот зарезервирован и недоступен.
- Девять арен.
- Для каждого бойца определены профиль движения и 33 именованных процедурных motion clips. Это описания/треки процедурной анимации, а не 33 законченных авторских sprite sequences.
- Исходные 14 бойцов опираются на портретный атлас и процедурное представление.
- Для 15 добавленных бойцов имеется атлас reference poses. Он даёт базовую позу, но не покадровые последовательности всех атак и реакций.
- Полная рисованная анимация ростера в двух направлениях, финальный layered art арен, эффекты и окончательная визуальная полировка **ещё не готовы**.

## Производственная архитектура

Принято целевое решение: **Godot 4.8 stable + C++20 GDExtension + LimboAI 1.9.x**. Решение зафиксировано в [ADR-0001](../../../docs/decisions/ADR-0001-godot-4-8-production-host.md), но переход **ещё не реализован**.

- Godot должен стать production editor/render/UI/scene/animation/import/export host.
- Существующий C++20 runtime остаётся единственным источником истины для физики боя, столкновений, RNG и шагов 60 Гц.
- GDExtension предоставляет типизированные команды старта, фиксации планов, продвижения тиков и read-only снимки/события. GDScript не дублирует правила боя.
- LimboAI формирует план до начала раунда и только до lock. Каждый результат проходит контракт **ровно 8 × Hand/Foot/Guard** из schemas/round-plan.v1.schema.json.
- Ошибка агента, таймаут или невалидный ответ должны вести к детерминированному C++ fallback. LLM не вмешивается в уже начавшийся бой.
- Опциональные LLM-инструменты разрешены только вне авторитетного match path — для разработки, объяснений или QA.
- До доказательства parity между native и Godot по одинаковым seed/планам активными сборками остаются текущие native hosts.

## Проверяемые контракты и сборка

- project.json задаёт продуктовую идентичность **Duck**, каноническую частоту 60 Гц и цель миграции.
- tools/validate_data.py проверяет roster/data/motion/arena paths, движковый контракт, имя Duck и форму round-plan.
- CMake собирает C++ hosts, тесты и отдельный тест голосового модуля. В активный presentation-layer добавлен необязательный voice player: обработанные OGG-фразы запускаются через ffplay по боевым событиям; F10 отключает/включает реплики. Pitch/DSP заранее подготовлен вне runtime; боевое ядро, RNG, replay и фиксированные 60 Гц не меняются. Банк устанавливается отдельно в src/02-Current-Source/v0.4.0/assets/audio/voices/lines/.
- GitHub Actions workflow-файлы находятся в .github/workflows. Наличие workflow само по себе не означает успешную проверку; статус проверяется по конкретному commit SHA.
- Основные команды из корня репозитория:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
~~~

Для Windows x64 используйте [WINDOWS_BUILD.md](../WINDOWS_BUILD.md) и workflow Windows native build.

## Открытые production-blockers

1. Сборка должна проходить из чистого checkout в Linux Debug/Release, Windows MSVC и sanitizer-конфигурации.
2. Нужно реализовать GDExtension и сравнение контрольных состояний native/Godot на одинаковых seed и планах.
3. Нужно завершить авторские sprite sequences и animation coverage для всех 29 бойцов, а не подменять их reference poses/procedural fallback.
4. Нужны финальные слоистые арены, VFX, HUD, меню, визуальная регрессия и читаемость боя.
5. Индивидуальные signature/passive эффекты должны быть подтверждены как подключённые к активному resolver и сбалансированные.
6. Требуются remappable controls, полноценная gamepad поддержка, доступная навигация и UX qualification.
7. Нужны версия save format, атомарное сохранение/восстановление и campaign persistence.
8. Нужны LimboAI integration tests: schema, timeout, malformed output, deterministic fallback, replay reproducibility и калибровка difficulty по playtests.
9. Нужны package qualification для Linux/Windows, performance budgets и независимая проверка прав на каждый распространяемый визуальный/шрифтовый asset.

## Definition of Done

Критерии и чек-листы собраны в [PRODUCTION_READINESS_2027-01-01.md](../../../docs/PRODUCTION_READINESS_2027-01-01.md). Называть Potreby production-ready можно только после прохождения всех обязательных P0–P4 gates, чистых сборок/пакетов, Godot/native parity, полного арт-покрытия, playtests и asset-license audit.

