# Potreby — Sovereign Roadmap 2027.1

**Локальный срез единого портфельного плана, не самостоятельная дорожная карта.**  
Канонический источник: [Reaper / SOVEREIGN-ROADMAP.md](https://github.com/Ivan-VHS/Reaper/blob/main/SOVEREIGN-ROADMAP.md)  
Машинный реестр: [sovereign-roadmap.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/sovereign-roadmap.v1.json)  
Локальная привязка: [sovereign-roadmap.binding.v1.json](sovereign-roadmap.binding.v1.json)  
Репозиторий: Ivan-VHS/Potreby · SHA источника `cb5c60fa3ab946dc2e64e5469577fb77295b810a`

## Роль и ограничения

**Tactical fighting game consuming HopeYouRise**  
Game-specific fighters, tactical combat, arenas, presentation, progression and release. It is a game application, not an engine.

- Keep Potreby gameplay and content in Potreby; keep reusable engine primitives in HopeYouRise.
- Use deterministic fixed-step combat and regression/replay fixtures.
- DAK owns OS launch/session and privileged system integration.
- Do not add an audio-production suite; consume versioned audio assets/events only.

## Общая очередность

S0 инвентаризация → S1 Reaper semantics/toolchain → S2 безопасная автоматизация → S3 OS/hardware → S4 research/workbenches → S5 engine/game → S6 release/independent verification.

## Задачи владельца

### POT-001 — Freeze game/product scope separately from HopeYouRise engine
**Фаза:** S5 · **Статус:** planned · **Риск:** medium  
**Зависимости:** нет  
**Приёмка:** game-specific combat, roster, arenas and progression owned by Potreby

### POT-002 — Verify deterministic combat model, 60 Hz tick and action validation
**Фаза:** S5 · **Статус:** planned · **Риск:** medium  
**Зависимости:** POT-001  
**Приёмка:** runtime Reaper acceptance suite and C17 integration regressions pass

### POT-003 — Integrate HopeYouRise engine APIs and DAK session boundary
**Фаза:** S5 · **Статус:** planned · **Риск:** medium  
**Зависимости:** HYR-002, DAK-003  
**Приёмка:** consumer build calls engine APIs; launch maturity reported separately

### POT-004 — Complete renderer, input, animation and asset pipeline
**Фаза:** S5 · **Статус:** planned · **Риск:** medium  
**Зависимости:** POT-002, POT-003  
**Приёмка:** visual regression, controller mapping and 60 FPS target evidence

### POT-005 — Add save/replay, arcade and local-versus progression
**Фаза:** S6 · **Статус:** planned · **Риск:** medium  
**Зависимости:** POT-004  
**Приёмка:** versioned saves and deterministic replay tests

## Правило завершения

Статус verified требует реализации на точном commit, свежих успешных обязательных checks и artifact/test evidence с SHA-256. Пропуск, неизвестность или устаревшее подтверждение блокируют продвижение. Менять приоритеты, зависимости и объём можно только в каноническом реестре Reaper.
