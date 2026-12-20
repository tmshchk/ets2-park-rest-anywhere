# Park & Rest Anywhere — ETS2 & ATS

[![Patreon — Support My Work](https://img.shields.io/badge/Patreon_%E2%80%94_Support_My_Work-FF424D?style=flat&logo=patreon&logoColor=white)](https://www.patreon.com/cw/ingword)

**[English](#english) · [Русский](#russian)**

<a id="english"></a>
## English

Rest anywhere on the ETS2 or ATS map: park safely, switch off the engine, apply the parking brake and press **F9**. The game pauses while the rest menu is open.

**v1.3.1 fixes a crash when entering the cab after loading a save** with Realistic Radio and Steam Overlay active. The crash occurred before the rest menu opened.

**Compatibility limitation** — This build requires the Windows x64 `dxgi.dll` with SHA-256 `4225e13f27a4f3a4a4738e64a57fa0949d8589f317fc6f8ec194b3a4d394a528`. If the system file differs, the plugin disables its renderer and the rest menu is unavailable. Keep [v1.3.0](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/tag/v1.3.0) if it works on your system. Do not replace Windows system files.

- American Truck Simulator **1.62.3.2** (Steam Build 27377655)
- Euro Truck Simulator 2 **1.62.4.2s** (Steam Build 27379130), **1.62.3.3**, **1.62.3.2**

**Windows x64 · DirectX 11 · Single-player**

[Full installation](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/download/v1.3.1/Park-Rest-Anywhere-v1.3.1-win64.zip) · [DLL only](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/download/v1.3.1/park_rest_anywhere.dll)

[Download the latest release for Windows x64](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/latest)

### How it works

Choose **1–24 hours** of rest. The menu shows the remaining GPS travel time and distance. With an active job, it also shows the cargo, delivery deadline, estimated arrival after resting and time left before the deadline. You can rest without a job, too.

![English rest menu: duration, GPS route and recovery estimate](docs/images/rest-menu-en.png)

Confirm with **Rest**. A short animated countdown plays, then game time advances and driver fatigue recovers. A full rest completely restores the driver; shorter breaks recover fatigue proportionally.

![English animated rest countdown](docs/images/rest-countdown-en.png)

*These examples show the menu without an active job. Delivery estimates use the current GPS route; they do not include future stops or World of Trucks real-time deadlines. Images restored from photos of the in-game interface.*

### Download and install

1. Close the game. For a fresh install, download the [ZIP](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/download/v1.3.1/Park-Rest-Anywhere-v1.3.1-win64.zip). To update, replace only the [DLL](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/download/v1.3.1/park_rest_anywhere.dll) and keep your INI.
2. For a fresh install, copy `park_rest_anywhere.dll` and `park_rest_anywhere.ini` into `<game>/bin/win_x64/plugins/` (create the folder if needed).
3. Keep fatigue simulation enabled. Park, switch off the engine, apply the parking brake and press **F9**.

This is a DLL plugin installed manually. It does not need activation in Mod Manager. The UI follows the game language: Russian for Russian, English for all others.

### Your driving and rest schedule

The included INI now defaults to **16 hours of driving and 8 hours of rest**. Together, they make a 24-hour cycle: leave at 06:00, drive for 16 hours, rest for 8 and start again at roughly 06:00. Extra stops and other time skips can shift that schedule. This is a gameplay preference, not a model of real-world drivers’ hours regulations.

Edit `park_rest_anywhere.ini` with any text editor to choose your own schedule or menu hotkey. Changes reload automatically.

```ini
[keys]
rest = F9

[schedule]
driving_hours = 16
rest_hours = 8

[interface]
rest_animation_seconds = 5
```

`rest_hours` is the sleep needed for full recovery; the menu still lets you choose a shorter or longer break. `rest_animation_seconds` is the real duration of the animation, not in-game hours. Hotkeys support combinations such as `CTRL+SHIFT+F9`. Updating the default INI does not automatically replace existing user settings.

> **A bed in the cab should be usable.** Both games have roadside pull-offs where trucks are already parked, yet many are not designated sleeping zones. The plugin lets you use those safe parking spots for rest as well.

[Build from source](BUILDING.md) · [Report an issue](https://github.com/tmshchk/ets2-park-rest-anywhere/issues) · [Third-party notices](THIRD-PARTY.txt)

### ☕ Fuel the Development

My truck runs on diesel, but I run on coffee.

All my mods and plugins are free and always will be. If you enjoy my work, consider buying me a virtual coffee on Patreon.

- $1 — A Little Thank You
- $5 — Buy Me a Coffee
- $10 — Coffee & Cookies

[Support me on Patreon](https://www.patreon.com/cw/ingword)

No paywalls. Just coffee, code, and trucks. 🚛

[Back to language selection](#park--rest-anywhere)

---

<a id="russian"></a>
## Русский

Отдыхайте в любом месте карты ETS2 или ATS: остановитесь в безопасном месте, заглушите двигатель, включите стояночный тормоз и нажмите **F9**. Пока меню отдыха открыто, игра стоит на паузе.

**В v1.3.1 исправлен вылет при переходе в кабину после загрузки сохранения** с включёнными Realistic Radio и оверлеем Steam. Игра закрывалась ещё до открытия меню отдыха.

**Ограничение совместимости** — Для этой сборки нужна системная `dxgi.dll` Windows x64 с SHA-256 `4225e13f27a4f3a4a4738e64a57fa0949d8589f317fc6f8ec194b3a4d394a528`. Если файл отличается, плагин отключает отрисовку и меню отдыха недоступно. Если у вас работает [v1.3.0](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/tag/v1.3.0), можно остаться на ней. Не заменяйте системные файлы Windows.

- American Truck Simulator **1.62.3.2** (Steam Build 27377655)
- Euro Truck Simulator 2 **1.62.4.2s** (Steam Build 27379130), **1.62.3.3**, **1.62.3.2**

**Windows x64 · DirectX 11 · Одиночная игра**

[Полный архив](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/download/v1.3.1/Park-Rest-Anywhere-v1.3.1-win64.zip) · [Только DLL](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/download/v1.3.1/park_rest_anywhere.dll)

[Скачать последний релиз для Windows x64](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/latest)

### Как это работает

Выберите **от 1 до 24 часов** отдыха. Меню показывает оставшиеся время и расстояние по навигатору. При активном заказе также видны груз, срок доставки, примерное прибытие после отдыха и запас времени до дедлайна. Без заказа отдых тоже доступен.

![Русское меню отдыха: длительность, маршрут и восстановление водителя](docs/images/rest-menu-ru.png)

Нажмите **«Отдохнуть»**. Пройдёт короткий анимированный отсчёт, затем игровое время перемотается, а усталость водителя уменьшится. Полный отдых полностью восстанавливает водителя; короткие перерывы восстанавливают силы пропорционально.

![Анимированный отсчёт отдыха на русском языке](docs/images/rest-countdown-ru.png)

*На примерах нет активного заказа. Расчёт доставки использует текущий маршрут GPS и не учитывает будущие остановки и реальные сроки заказов World of Trucks. Изображения восстановлены из фотографий игрового интерфейса.*

### Скачать и установить

1. Закройте игру. Для первой установки скачайте [ZIP](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/download/v1.3.1/Park-Rest-Anywhere-v1.3.1-win64.zip). При обновлении замените только [DLL](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/download/v1.3.1/park_rest_anywhere.dll) и сохраните свой INI.
2. При первой установке скопируйте `park_rest_anywhere.dll` и `park_rest_anywhere.ini` в `<game>/bin/win_x64/plugins/`. При необходимости создайте папку `plugins`.
3. Оставьте симуляцию усталости включённой. Остановитесь, заглушите двигатель, включите стояночный тормоз и нажмите **F9**.

Это DLL-плагин с ручной установкой. Активировать его в менеджере модов не требуется. При русском языке игры интерфейс русский, при любом другом — английский.

### Свой режим езды и отдыха

В комплектном INI теперь установлены **16 часов езды и 8 часов отдыха**. Вместе они образуют суточный цикл: выехали в 06:00, ехали 16 часов, поспали 8 — и снова отправились в путь примерно в 06:00. Дополнительные остановки и другие перемотки времени могут сдвигать этот график. Это удобная игровая схема, а не воспроизведение реальных норм труда водителей.

Чтобы выбрать свой режим или кнопку меню, откройте `park_rest_anywhere.ini` любым текстовым редактором. Изменения подхватываются автоматически.

```ini
[keys]
rest = F9

[schedule]
driving_hours = 16
rest_hours = 8

[interface]
rest_animation_seconds = 5
```

`rest_hours` — длительность сна для полного восстановления; в меню можно выбрать более короткий или длинный отдых. `rest_animation_seconds` — реальные секунды анимации, а не игровые часы. Можно задавать сочетания клавиш, например `CTRL+SHIFT+F9`. Новые настройки по умолчанию не заменяют автоматически пользовательский INI.

> **Спальное место в кабине должно работать.** В обеих играх встречаются дорожные карманы, где уже стоят припаркованные грузовики, но многие из этих мест не считаются зонами сна. Плагин позволяет отдыхать и на таких безопасных стоянках.

[Сборка из исходников](BUILDING.ru.md) · [Сообщить об ошибке](https://github.com/tmshchk/ets2-park-rest-anywhere/issues) · [Лицензии библиотек](THIRD-PARTY.txt)

### ☕ Топливо для разработки

Мой грузовик ездит на дизеле, а я — на кофе.

Все мои моды и плагины бесплатны и всегда будут бесплатными. Если вам нравится моя работа, можете угостить меня виртуальным кофе на Patreon. Это исключительно добровольная финансовая поддержка автора.

- $1 — Небольшое спасибо
- $5 — Угостить кофе
- $10 — Кофе с печеньками

[Поддержать меня на Patreon](https://www.patreon.com/cw/ingword)

Никакого платного доступа. Только кофе, код и грузовики. 🚛

[К выбору языка](#park--rest-anywhere)
