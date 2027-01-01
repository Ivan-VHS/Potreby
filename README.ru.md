<!-- Potreby README · Русский · top-tier repository identity v1 -->
<!-- Potreby / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="Potreby editorial identity cover" width="100%" />
<h1>Potreby — нативный тактический файтинг для Linux</h1>
<p><strong>Спланируйте обмен ударами. Зафиксируйте восемь действий. Просмотрите детерминированный ход боя.</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## Обзор

Potreby — прототип нативного файтинга для Linux, построенный вокруг тактического планирования, а не ввода команд в реальном времени. Перед раундом обе стороны составляют упорядоченный план; после фиксации обоих планов обмен автоматически разыгрывается в детерминированной симуляции с частотой 60 Гц. Potreby — отдельная игра-потребитель движка, а не сам универсальный движок HopeYouRise.

## Игровые возможности

- Планирование раунда из восьми шагов: каждая сторона фиксирует ровно восемь упорядоченных ячеек Hand, Foot или Guard.
- Детерминированное разрешение: раунд начинается после фиксации обоих планов; ручное перемещение и атаки во время разрешения недоступны.
- 29 именованных бойцов в текущем каталоге; зарезервированный 30-й слот недоступен для выбора.
- Девять арен и версионированные данные бойцов, арен и ресурсов.
- Боевая геометрия: контакты hitbox, hurtbox и pushbox, блок, hitstop, оглушение, столкновения и размены.
- Для 15 добавленных бойцов есть материалы pose-atlas; исходные 14 используют портреты и векторные/процедурные резервные варианты, пока продолжается работа над анимацией.

## Структура раунда

```text
Выберите бойца и арену → подготовьте восемь ячеек Hand / Foot / Guard → зафиксируйте оба плана → разыграйте обмен → изучите результат.
```

## Быстрый старт

Требуется Ubuntu/Debian со средствами C++20, CMake, файлами разработки X11 и libpng. Перед запуском установите зависимости.

Установите зависимости для сборки:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libpng-dev
```

Клонируйте репозиторий и запустите игру:

```bash
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby
bash run-potreby.sh
```

## Сборка и проверка

Соберите проект и запустите набор проверок:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
reaper reaper/tools/validate_project_data.rpr
reaper reaper/tools/validate_asset_manifests.rpr
```

## Границы и зрелость

Potreby — прототип с явными границами реализации. Каталог бойцов, атласы, система планирования и боевая симуляция не означают, что все анимации, визуальные эффекты или продуктовые функции завершены. Перед оценкой зрелости изучите актуальный статус и список готовности к производству. Миграция Python → Reaper через AST не завершена, пока не пройдены проверки семантического, runtime-, ошибочного, граничного и восстановительного паритета.

## Распределение ответственности

Potreby отвечает за собственный состав бойцов, арены, параметры боя, представление и баланс. HopeYouRise — отдельный универсальный игровой движок, а не название этой игры. Reaper отвечает за игровую политику, проверку данных и оркестрацию; проверенный нативный код — за границу реального времени.

## Документация

- [Controls guide](src/02-Current-Source/v0.4.0/docs/controls.md)
- [Active implementation status](src/02-Current-Source/v0.4.0/docs/status.md)
- [Production readiness checklist](docs/PRODUCTION_READINESS_2027-01-01.md)
- [Project Atlas](docs/PROJECT_ATLAS.md)
- [Documentation](docs/)
- [Contributing](docs/CONTRIBUTING_2.md)
- [License](LICENSE)

## Участие и лицензия

Contributions should respect the documented game/engine boundary and the implementation status. See [CONTRIBUTING.md](docs/CONTRIBUTING_2.md) and [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). The project is a tactical fighting-game prototype; current maturity is documented explicitly.</sub>

## Визуальная айдентика и доказательства

Обложка — редакционный элемент айдентики, а не скриншот игрового процесса. Атласы бойцов, схемы боя и концепты объясняют дизайн, но не подтверждают работу сборки. Настоящий кадр игры должен указывать версию, коммит, среду Linux, путь рендеринга и seed сценария. Он должен показывать восьмишаговое планирование и детерминированное разрешение именно так, как они реализованы, без дорисовки гипотетических функций.

---

> 谋定而后动，动则有序。
