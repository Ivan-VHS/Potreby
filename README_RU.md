# Potreby

Детерминированная инженерная основа файтинга для DAK: фиксированный шаг симуляции, явные таблицы боевых данных, воспроизводимые входные последовательности и многослойные контракты арен.

<p align="center">
  <img src="POTREBY_8K_Impact_ContactSheet.jpg" alt="Контактный лист визуальных материалов Potreby" width="32%" />
  <img src="POTREBY_Impact_03_Illidia_vs_Blob.gif" alt="Исследование боевого эффекта Potreby" width="32%" />
  <img src="selected-character-atlas.webp" alt="Референс атласа бойцов Potreby" width="32%" />
</p>
<p align="center"><sub>Архивный контактный лист · исследование impact-анимации · референс атласа. Это материалы для ориентира, а не заявление о готовности финальных игровых анимаций.</sub></p>

| Система | Контракт | Состояние |
|---|---|---|
| Время симуляции | Целые микросекунды и накопитель 60 тиков/с | Добавлен модуль часов Reaper |
| Боевой решатель | Reaper .rpr, startup / active / recovery, hitstop и guard | Прототип 0.4.0; native host ещё не подключён |
| Композиция сцены | Упорядоченные слои, Q16-параллакс, U16-непрозрачность; профили Helios и Industar | Добавлен контракт данных; рендерер и ассеты отдельно |
| Генерация WAV | Детерминированный PCM16 WAV, только offline | Отдельная утилита C++20 |

## Сборка и проверка

Требуются CMake 3.20+, компилятор C++20, X11 development files и libpng для native host.

~~~sh
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby

cmake -S 02-Current-Source/v0.4.0 -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure

# Справка и версия native host
./02-Current-Source/v0.4.0/release/bin/potreby --help
./02-Current-Source/v0.4.0/release/bin/potreby --version
~~~

В многоконфигурационных генераторах бинарник может находиться в подкаталоге конфигурации, например Release. Native host пока является интеграционным прототипом, а не подключённым Reaper real-time host с рендерером и физическим вводом.

## Offline WAV-утилита

Генератор WAV намеренно вынесен за пределы игрового runtime. Он создаёт короткий моно PCM16-тон на целочисленном фазовом аккумуляторе и огибающей; он не загружает сэмплы, не воспроизводит звук и не добавляет аудиоподсистему в Potreby.

~~~sh
cmake --build build/potreby --target potreby_wav_synth
build/potreby/potreby_wav_synth --self-test
build/potreby/potreby_wav_synth --output preview.wav --frequency 440 --sample-rate 22050 --duration-ms 180
~~~

В многоконфигурационных генераторах утилита также может быть размещена в подкаталоге конфигурации сборки.

## Исходники Reaper

Публичная точка входа: 02-Current-Source/v0.4.0/reaper/source/potreby.rpr. Импортируемые модули разделяют таблицы контента, симуляцию, CPU-политику, аркадный маршрут, целочисленное время, записи реплея и данные слоёв сцены. Запись реплея хранит нормализованные входы обоих игроков и контрольную сумму мира после шага; постоянное хранение файлов реплеев остаётся отдельной задачей.

Acceptance-программы Reaper находятся в 02-Current-Source/v0.4.0/reaper/tests и рассчитаны на reference runtime Reaper v1. Во время этого обновления runtime был недоступен, поэтому Reaper-тесты **подготовлены, но не объявляются запущенными**. Native CMake/CTest не исполняет программы .rpr.

## Архитектурные решения

- [Индекс ADR](ADR/README.md)
- [Архитектура и статус реализации](02-Current-Source/v0.4.0/docs/status-2026-12-24.md)
- [Известные противоречия и открытые решения продукта](01-Product-Canon/CONFLICTS_AND_OPEN_DECISIONS.md)
- [Архив и происхождение материалов](ARCHIVE_OVERVIEW.md)

Существующее противоречие между тактическим продуктовым дизайном и real-time прототипом Reaper остаётся открытым. Это обновление добавляет воспроизводимые инженерные контракты, но не выдаёт за готовые native presentation, финальные анимации, интеграцию с рабочим столом DAK, сетевую игру или промышленное хранение реплеев.
