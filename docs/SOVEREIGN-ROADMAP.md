# Potreby — Sovereign Roadmap 2027.1

**Срез единого портфельного плана.** Самостоятельной дорожной картой этот файл не является.  
**Канонический источник:** [Ivan-VHS/Reaper / SOVEREIGN-ROADMAP.md](https://github.com/Ivan-VHS/Reaper/blob/main/SOVEREIGN-ROADMAP.md)  
**Машинный реестр:** [sovereign-roadmap.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/sovereign-roadmap.v1.json)  
**Локальная привязка:** sovereign-roadmap.binding.v1.json  
**Версия:** 2027.1 · **Репозиторий:** Ivan-VHS/Potreby

## Назначение и границы

**Роль:** Tactical fighting game consuming HopeYouRise.  
**Фокус:** Game-specific fighters, tactical combat, arenas, presentation, progression and release. It is a game application, not an engine.

- Keep Potreby gameplay and content in Potreby; keep reusable engine primitives in HopeYouRise.
- Use deterministic fixed-step combat and regression/replay fixtures.
- DAK owns OS launch/session and privileged system integration.
- Do not add an audio-production suite; consume versioned audio assets/events only.

## Порядок портфеля

- **S0:** единая инвентаризация, владение, binding и консолидация документов.
- **S1:** семантика и toolchain Reaper.
- **S2:** типизированные межрепозиторные контракты и безопасная автоматизация.
- **S3:** нативная система, hardware и evidence.
- **S4:** исследовательские и производственные workbenches.
- **S5:** игровой движок и игра-клиент.
- **S6:** релизы, совместимость и независимая проверка.

Локальный список ниже показывает только задачи-владельцы этого репозитория. Зависимости и статусы синхронизируются с каноническим JSON. Нельзя переупорядочивать задачи локально или считать зависимость выполненной без receipt.

## Задачи репозитория

### POT-001 — Freeze game/product scope separately from HopeYouRise engine
**Фаза:** S5 · **Статус:** planned  
**Зависимости:** нет  
**Приёмка:** game-specific combat, roster, arenas and progression owned by Potreby

### POT-002 — Verify deterministic combat model, 60 Hz tick and action validation
**Фаза:** S5 · **Статус:** planned  
**Зависимости:** POT-001  
**Приёмка:** runtime Reaper acceptance suite and C17 integration regressions pass

### POT-003 — Integrate HopeYouRise engine APIs and DAK session boundary
**Фаза:** S5 · **Статус:** planned  
**Зависимости:** HYR-002, DAK-003  
**Приёмка:** consumer build calls engine APIs; launch maturity reported separately

### POT-004 — Complete renderer, input, animation and asset pipeline
**Фаза:** S5 · **Статус:** planned  
**Зависимости:** POT-002, POT-003  
**Приёмка:** visual regression, controller mapping and 60 FPS target evidence

### POT-005 — Add save/replay, arcade and local-versus progression
**Фаза:** S6 · **Статус:** planned  
**Зависимости:** POT-004  
**Приёмка:** versioned saves and deterministic replay tests

## Критерий завершения

Статус **verified** допустим только при наличии результата реализации на точном commit, свежих успешных обязательных checks и artifact/test evidence с SHA-256. Отсутствующие или устаревшие данные не являются PASS.

## Исполнение

Reaper формирует порядок и проверяет условия. Реализация производится в этом репозитории его нативными инструментами и языками. До прохождения S2 удалённое автономное изменение репозитория запрещено; локальные изменения — только на чистой topic branch с явным подтверждением, ограниченными путями и восстановлением.
