## English

**v1.3.1 fixes a crash when entering the cab after loading a save** with Realistic Radio and Steam Overlay active. The crash occurred before the rest menu opened.

**Compatibility limitation** — This build requires the Windows x64 `dxgi.dll` with SHA-256 `4225e13f27a4f3a4a4738e64a57fa0949d8589f317fc6f8ec194b3a4d394a528`. If the system file differs, the plugin disables its renderer and the rest menu is unavailable. Keep [v1.3.0](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/tag/v1.3.0) if it works on your system. Do not replace Windows system files.

### What changed

The crash dump showed a loop in the DirectX 11 Present call chain that exhausted the thread stack. Park & Rest now uses a DXGI layout measured outside the game. It no longer creates a temporary graphics device and swap chain when loading a save.

The overlay preserves previous Present and Present1 handlers, detects recursive calls and logs the first frame handoff. No changes to Realistic Radio or Steam settings are required.

**Tested in ETS2 1.62.4.2s on Windows x64 with DirectX 11.** The save loaded and the rest menu rendered. ATS was not retested for this release. The verified DLL retains the build ID `1.3.1-test2` in the log.

[Full installation](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/download/v1.3.1/Park-Rest-Anywhere-v1.3.1-win64.zip) · [DLL only](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/download/v1.3.1/park_rest_anywhere.dll)

Close the game. For a fresh install, extract the DLL and INI into `bin/win_x64/plugins/`. To update, replace only `park_rest_anywhere.dll` and keep your INI.

## Русский

**В v1.3.1 исправлен вылет при переходе в кабину после загрузки сохранения** с включёнными Realistic Radio и оверлеем Steam. Игра закрывалась ещё до открытия меню отдыха.

**Ограничение совместимости** — Для этой сборки нужна системная `dxgi.dll` Windows x64 с SHA-256 `4225e13f27a4f3a4a4738e64a57fa0949d8589f317fc6f8ec194b3a4d394a528`. Если файл отличается, плагин отключает отрисовку и меню отдыха недоступно. Если у вас работает [v1.3.0](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/tag/v1.3.0), можно остаться на ней. Не заменяйте системные файлы Windows.

### Что изменилось

Дамп показал, что вызовы DirectX 11 Present зацикливались и исчерпывали стек потока. Теперь Park & Rest использует расположение методов DXGI, определённое вне игры. При загрузке сохранения плагин больше не создаёт временное графическое устройство и цепочку буферов.

Плагин сохраняет предыдущие обработчики Present и Present1, распознаёт повторный вход и записывает в журнал передачу управления на первом кадре. Менять настройки Realistic Radio и Steam не требуется.

**Проверено в ETS2 1.62.4.2s на Windows x64 с DirectX 11.** Сохранение загрузилось, меню отдыха отрисовалось. В ATS эту версию повторно не проверяли. В журнале проверенная DLL сохранила обозначение сборки `1.3.1-test2`.

[Полный архив](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/download/v1.3.1/Park-Rest-Anywhere-v1.3.1-win64.zip) · [Только DLL](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/download/v1.3.1/park_rest_anywhere.dll)

Закройте игру. Для первой установки распакуйте DLL и INI в папку `bin/win_x64/plugins/`. При обновлении замените только `park_rest_anywhere.dll` и сохраните свой INI.

## ☕ Support My Work

All my plugins are free and always will be. If you'd like to support future updates and new projects, you can buy me a coffee on Patreon.

[Support me on Patreon](https://www.patreon.com/cw/ingword)

No paywalls. Just coffee, code, and trucks. 🚛
