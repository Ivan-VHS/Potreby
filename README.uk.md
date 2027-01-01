<!-- Potreby README · Українська · top-tier repository identity v1 -->
<!-- Potreby / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="Potreby editorial identity cover" width="100%" />
<h1>Potreby — нативна тактична гра-файтинг для Linux</h1>
<p><strong>Сплануйте обмін ударами. Зафіксуйте вісім дій. Перегляньте детермінований перебіг бою.</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## Огляд

Potreby — прототип нативної гри-файтингу для Linux, побудований навколо тактичного планування, а не введення команд у реальному часі. Перед раундом обидві сторони формують впорядкований план; після фіксації обох планів обмін автоматично розігрується в детермінованій симуляції з частотою 60 Гц. Potreby є окремою грою-користувачем рушія, а не самим універсальним рушієм HopeYouRise.

## Ігрові можливості

- Планування раунду з восьми кроків: кожна сторона фіксує рівно вісім упорядкованих клітинок Hand, Foot або Guard.
- Детерміноване розігрування: раунд починається після фіксації обох планів; ручне переміщення й атаки під час розігрування недоступні.
- 29 іменованих бійців у поточному каталозі; зарезервований 30-й слот недоступний для вибору.
- Дев’ять арен і версійовані дані бійців, арен та ресурсів.
- Геометрія бою: контакти hitbox, hurtbox і pushbox, блок, hitstop, оглушення, зіткнення та обміни ударами.
- Для 15 доданих бійців є матеріали pose-atlas; для початкових 14 використовуються портрети та векторні/процедурні резервні варіанти, поки триває робота над анімацією.

## Структура раунду

```text
Оберіть бійця й арену → підготуйте вісім клітинок Hand / Foot / Guard → зафіксуйте обидва плани → розіграйте обмін → перегляньте результат.
```

## Швидкий старт

Потрібне середовище Ubuntu/Debian із засобами C++20, CMake, файлами розробки X11 і libpng. Перед запуском встановіть залежності.

Установіть залежності для збирання:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libpng-dev
```

Клонуйте репозиторій і запустіть гру:

```bash
git clone https://github.com/Ivan-VHS/Potreby.git
cd Potreby
bash run-potreby.sh
```

## Збирання та перевірка

Зберіть проєкт і запустіть набір перевірок:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
reaper reaper/tools/validate_project_data.rpr
reaper reaper/tools/validate_asset_manifests.rpr
```

## Межі й зрілість

Potreby — прототип із визначеними межами реалізації. Каталог бійців, атласи, система планування й симуляція бою не означають, що всі анімації, візуальні ефекти чи продуктові функції завершені. Перед оцінюванням зрілості перегляньте актуальний статус і перелік готовності до виробництва. Міграція Python → Reaper через AST не завершена, доки не пройдено перевірки семантичного, runtime-, помилкового, граничного та відновлювального паритету.

## Розподіл відповідальності

Potreby відповідає за власний склад бійців, арени, параметри бою, подання й баланс. HopeYouRise є окремим універсальним ігровим рушієм, а не назвою цієї гри. Reaper відповідає за ігрові політики, перевірку даних та оркестрацію процесів; перевірений нативний код — за межу роботи в реальному часі.

## Документація

- [Controls guide](src/02-Current-Source/v0.4.0/docs/controls.md)
- [Active implementation status](src/02-Current-Source/v0.4.0/docs/status.md)
- [Production readiness checklist](docs/PRODUCTION_READINESS_2027-01-01.md)
- [Project Atlas](docs/PROJECT_ATLAS.md)
- [Documentation](docs/)
- [Contributing](docs/CONTRIBUTING_2.md)
- [License](LICENSE)

## Участь і ліцензія

Contributions should respect the documented game/engine boundary and the implementation status. See [CONTRIBUTING.md](docs/CONTRIBUTING_2.md) and [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). The project is a tactical fighting-game prototype; current maturity is documented explicitly.</sub>

## Візуальна айдентика та докази

Обкладинка — редакційний елемент айдентики, а не скриншот ігрового процесу. Атласи бійців, схеми бою та концепти пояснюють дизайн, але не підтверджують роботу збірки. Справжній кадр гри має вказувати версію, коміт, середовище Linux, шлях рендерингу та seed сценарію. Він повинен показувати восьмикрокове планування й детерміноване розв’язання саме так, як вони реалізовані, без домальовування гіпотетичних функцій.

---

> 谋定而后动，动则有序。
