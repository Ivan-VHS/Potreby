# Potreby — поисковая видимость, игровое сообщество и рост

**Назначение:** сделать игру понятной игроку, привлечь релевантную аудиторию и измерять реальное вовлечение. Это план, а не обещание роста рейтинга, загрузок или дохода.

## Игровое позиционирование
A native 2D tactical fighting game in which both fighters prepare exactly eight action slots, choosing Hand, Foot or Guard for each slot, followed by a procedural automatic round simulation.

**Аудитория:** fighting-game players, arcade fans, game developers, competitive players and creators interested in tactical action planning.

**Поисковые намерения:** understand the eight-slot round-planning mechanic, inspect fighters and arenas, view match demonstrations, verify supported platforms and follow native releases.

**Тематические направления:** tactical fighting game; eight-slot combat planning; procedural fighting game simulation; native arcade fighting game; Hand Foot Guard round strategy.

**Канон игровой механики:** Preserve the canonical round-based mechanic exactly: both fighters independently fill eight slots with Hand, Foot or Guard before the procedural automatic simulation. Do not market the game as ordinary real-time WASD/button-controlled fighting. State the verified roster/platform count and release maturity precisely.

## SEO и Google Visibility
- Согласовать README, страницу продукта, руководство по управлению, описание режима боя, roster, арены и release notes.
- На первом экране объяснить ключевой цикл: оба игрока заполняют ровно 8 ячеек; каждая ячейка — Hand, Foot или Guard; затем запускается процедурная автоматическая симуляция раунда.
- Публиковать настоящие скриншоты, геймплейные GIF/видео, описания бойцов, правила тактики, replay и технические заметки. Указывать версию и платформу сборки.
- Для каждой публичной страницы писать уникальный title и description, использовать семантическую структуру, один H1, доступные ссылки и содержательные alt-тексты.
- Не подменять тактическую систему real-time управлением, не заявлять о полном roster или платформенной поддержке без соответствующего состояния текущего релиза.
- Canonical и sitemap добавлять лишь после подтверждения production-домена и base path. Затем верифицировать Search Console и контролировать запросы, показы, клики, CTR и индексирование.

## Поисковые боты и приватные поверхности
Открытая страница игры, документация и релизные заметки могут индексироваться. Внутренние редакторы, debug UI, тестовые replay, локальные сборки, приватные игровые данные и pipeline-отчёты не должны попадать в выдачу. Для случайно опубликованной внутренней панели использовать `noindex`; `robots.txt` не заменяет контроль доступа. Не закрывать ресурсы, необходимые для отображения публичной страницы.

## AMP
AMP не нужен для интерактивного игрового сайта, roster или приложения. Оставить демонстрации и инструкции в основной HTML-версии. Рассматривать AMP можно только для отдельной редакционной статьи, если это оправдано публикацией и сохраняется эквивалентность контента и canonical-связь. AMP не даёт гарантированного бонуса к ранжированию.

## SERM — репутация игрового продукта
Использовать реальные issues, отзывы игроков, changelog, воспроизводимые баг-репорты и подтверждённые результаты тестирования. В ответе на дефект указывать версию, платформу, fighter/arena, последовательность действий, ожидаемое и фактическое поведение, replay или лог при наличии и статус исправления. Не создавать фиктивные обзоры, рейтинги и обещания competitive balance.

## SMM — игровая дистрибуция
Показывать тактическую механику, сравнение стратегий Hand/Foot/Guard, разные раунды, персонажей, арены, replays и честные release demos. Делать короткий клип, подробный разбор и заметку о версии на основе одного реального игрового фрагмента. Ссылаться на страницу или релиз, добавлять UTM-параметры, избегать спама и накрутки.

## CRM и жизненный цикл игрока
Не требовать учётную запись для просмотра правил и локальной игры, если нет реальной сервисной необходимости. Контакты собирать только при добровольной подписке, beta-тестировании или обращении в поддержку. В Google Sheets использовать псевдонимный ID, не записывать игровые никнеймы, email, возраст и другие персональные данные без цели и согласия. Этапы: посетитель → заинтересованный игрок → beta tester → активный игрок → участник сообщества / contributor / покупатель (если появится коммерческая модель).

## ROI и игровые KPI
Для игры измерять не только деньги: первый завершённый матч, повторную игру, завершение onboarding, использование replay, bug-free session, удержание и качество обратной связи.
- CTR = clicks / impressions.
- Activation = first completed match / eligible onboarding sessions.
- Retention = returning active players / prior active cohort.
- CAC = attributable marketing spend / new paying players.
- ROAS = attributed revenue / ad spend.
- ROI = (attributed gross profit − attributable campaign cost) / attributable campaign cost.
Не считать просмотры роликов, скачивания и звёзды доходом. Отдельно учитывать free-to-play/open-source adoption и реальные денежные поступления.

## Google Sheets
Скопировать `growth/google_sheets_dashboard.gs` в **Extensions → Apps Script** новой Google-таблицы и запустить `setupGrowthWorkbook()`. Скрипт создаёт вкладки Campaigns, CRM, Reputation, Content и Dashboard и рассчитывает CTR, lead rate, CAC, ROAS и ROI по валовой прибыли. Он работает с активной таблицей, не отправляет данные наружу. Для кампаний использовать единые UTM-значения. Не помещать в таблицу приватные данные игроков, учётные данные и закрытые crash dumps.

## Аудит и порядок запуска
Запустить `python growth/search_visibility_audit.py` из корня репозитория; `--strict` включает строгую проверку публичных HTML-страниц.

1. Проверить, что описание игрового цикла точно отражает 8 слотов Hand / Foot / Guard и автоматическую симуляцию.
2. Опубликовать один реальный матч, руководство по тактике и один проверенный release guide.
3. Подтвердить production-домен, canonical, sitemap и Search Console.
4. Запускать кампании с UTM-разметкой и измерять переход до первого завершённого матча.
5. Ежемесячно анализировать onboarding, retention, ошибки и затраты поддержки.

**Основное целевое действие:** A player understands the eight-slot tactical round, watches a representative match and downloads or builds the verified release.


## 2027 market positioning, commercial model and competitive plan

### Market position
Position Potreby as a **tactical fighting-game prototype built around simultaneous, precommitted action plans**. Its signature loop is simple to explain: each side commits to an ordered eight-slot plan using Hand, Foot or Guard, then the round resolves automatically in a deterministic 60 Hz simulation. Sell the tension of prediction and counter-planning—not a finished online fighter or a full animation roster.

**Primary audience:** fighting-game players who enjoy tactical prediction, turn-based combat, replayable matchups and experimental indie mechanics. **Secondary audience:** creators who enjoy sharing match plans, matchup breakdowns and cinematic combat clips.

### Competitive frame
The direct reference set includes Your Only Move Is HUSTLE and Toribash, both of which establish an audience for unusual turn-based fighting and player-authored combat sequences. Potreby's differentiator is its fixed eight-slot Hand/Foot/Guard planning format and deterministic round resolution. Do not claim superior combat depth, online play, rollback netcode or complete animation coverage. References: [Your Only Move Is HUSTLE on Steam](https://store.steampowered.com/app/2212330/Your_Only_Move_Is_HUSTLE/), [Toribash on Steam](https://store.steampowered.com/app/248570/).

### Commercial model
- **Prototype Preview:** clearly labeled demo builds, a playable core loop and a public feedback channel.
- **Early Access / Premium Release (future):** one-time game purchase when content, stability, progression and support are ready for that promise.
- **Optional add-ons (future):** soundtrack, artbook, cosmetic content or expansion packs only when the assets and rights are ready.
- **Creator/community program:** replay challenges, community tournaments and licensed user-created content where the current game supports them.

Potreby is not a SaaS product. Do not introduce subscriptions or recurring billing without recurring online services that players actually value. Do not imply Steam release, online PvP, spectator tools, mod marketplace or cross-platform builds until they exist.

### SEO and store-discovery architecture
Build the product's discovery around a clear gameplay description and strong visual evidence. Target phrases: tactical fighting game, turn-based fighting game, strategic fighting game, simultaneous action planning, indie martial arts game, deterministic combat simulation. Publish a short trailer, a GIF showing plan selection and resolution, a character/arena overview and a transparent prototype-status FAQ. The Steam-facing page should answer: what players do, how a round works, what is currently playable, what platforms are supported and what is still in development.

### Market activity: first 90 days
1. **Days 1–30:** produce a 45–60 second mechanic trailer, a clear eight-slot tutorial and a small downloadable/demo build if the current release process supports it.
2. **Days 31–60:** run a structured community playtest, publish weekly developer logs and collect feedback on readability, combat decisions and animation clarity.
3. **Days 61–90:** release a balanced prototype update, host a community challenge around a fixed matchup and publish a retrospective showing which player feedback changed the game.

Use Steam community tools, relevant fighting-game/indie-game forums, short-form gameplay clips and a moderated community space. Follow platform/community rules; avoid bought engagement or fake reviews.

### Growth scorecard
Track demo-to-first-match activation, completed rounds, repeat sessions, tutorial completion, crash rate, player return rate, meaningful feedback submissions and wishlists/follows where those platforms provide the data. Keep marketing reach separate from active players and paid conversion.

### Proof gates
Show the actual roster/animation coverage, tested OS requirements and current gameplay boundaries. Never describe the 29-entry roster as 29 fully animated fighters, or the prototype as a finished commercial game.