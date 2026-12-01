# Park & Rest Anywhere

[![Patreon — Support My Work](https://img.shields.io/badge/Patreon_%E2%80%94_Support_My_Work-FF424D?style=flat&logo=patreon&logoColor=white)](https://www.patreon.com/cw/ingword)

**English** | [Русский](README.ru.md)

Searching for designated rest stops gets tiring. Your truck has a sleeper behind the cab — it makes sense to park somewhere safe and get some sleep. This plugin lets you rest anywhere on the ETS2 map.

## Requirements

Windows x64, DirectX 11, **ETS2 1.62.3.2 / 1.62.3.3**, single-player. The plugin checks the exact supported executables; other builds are not supported. Keep fatigue simulation enabled. Updates to ETS2 may require a new plugin version.

## Installation

1. Close ETS2 and download the ZIP from [Releases](https://github.com/tmshchk/ets2-park-rest-anywhere/releases/latest).
2. Copy `park_rest_anywhere.dll` and `park_rest_anywhere.ini` into `Euro Truck Simulator 2/bin/win_x64/plugins/`. Create the `plugins` folder if needed. This is a DLL plugin, not an `.scs` file for Mod Manager or Workshop.

## Resting

Stop in a safe place, switch off the engine, apply the parking brake and press **F9**. The game pauses while the menu is open. Choose **1–24 hours**, check the delivery estimate and click **Rest**. A short animated countdown shows the time passing.

The menu shows your cargo, route, remaining GPS travel time and distance, deadline, and estimated arrival after resting. Arrival estimates use the current GPS route; they do not account for future stops or World of Trucks real-time deadlines. Russian game language uses Russian UI; all other languages use English.

## Settings

Edit `park_rest_anywhere.ini` next to the DLL. Changes reload automatically.

```ini
[keys]
rest = F9

[schedule]
rest_hours = 6
driving_hours = 18

[interface]
rest_animation_seconds = 5
```

Defaults allow **18 hours of driving** and require **6 hours of rest** for full recovery. Shorter rests recover fatigue proportionally. Hours can contain decimals, such as `6.5`. `rest_animation_seconds` controls real seconds of animation (3–60), not in-game sleep duration. Hotkeys can use modifiers, for example `CTRL+SHIFT+F9`.

To uninstall, close the game and remove the DLL and INI. For troubleshooting, include `park_rest_anywhere.log` from the plugin folder and your game version in an issue. Back up your profile before first use.

Third-party notices: [THIRD-PARTY.txt](THIRD-PARTY.txt).

## Build from source

See [BUILDING.md](BUILDING.md) for the toolchain, build commands and optional executable checks.

## ☕ Fuel the Development

My truck runs on diesel, but I run on coffee.

All my mods and plugins are free and always will be. If you enjoy my work, consider buying me a virtual coffee on Patreon.

- $1 — A Little Thank You
- $5 — Buy Me a Coffee
- $10 — Coffee & Cookies

[Support me on Patreon](https://www.patreon.com/cw/ingword)

No paywalls. Just coffee, code, and trucks. 🚛
