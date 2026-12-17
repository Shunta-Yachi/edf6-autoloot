# EDF6AutoLoot

[日本語](README.md) | English

An in-mission automatic item collection plugin for **Earth Defense Force 6 (PC / Steam)**.  
Drop the files into `EDFModLoader`'s `Mods\Plugins` folder and play.

## Features

- Automatically collects dropped **Weapon crates (green)** and **Armor crates (red)** during missions regardless of distance.
- Leaves **Health crates (small / large)** out of auto-collection by default so you can still pick them up manually when needed (configurable via INI).
- Reuses the game's native pickup sound effects, HUD notifications, and online synchronization.
- Uses a non-conflicting hook site: works standalone or alongside `Lootmaster.dll`, `Patcher.dll` (`ChangePickupLimits.txt`), and [EDF6HealCap](https://github.com/Shunta-Yachi/edf6-healcap).

## Requirements

- Earth Defense Force 6 (PC / Steam)
- `EDFModLoader` (`winmm.dll` / `ModLoader.ini`)

## Installation

1. Download the latest ZIP archive from the [Releases](https://github.com/Shunta-Yachi/edf6-autoloot/releases) page (or build from source).
2. Extract the archive and merge its `Mods` folder into your EDF 6 installation folder.  
   If copying manually, place the following files in `<EDF6 Install Folder>\Mods\Plugins\`:
   - `EDF6AutoLoot.dll` (required)
   - `EDF6AutoLoot.ini` (optional; defaults apply if omitted)

> If `EDF6AutoLoot.ini` is not found in `Mods\Plugins\`, the plugin falls back to checking the EDF 6 installation root folder.

## Verification

After launching the game, **`EDF6AutoLoot.log`** is created in your EDF 6 installation folder.  
If the log contains `Hook installed successfully!` and `Initialization succeeded.`, the plugin is active.

## Configuration (`EDF6AutoLoot.ini`)

```ini
[AutoLoot]
Enabled=1
CollectWeapon=1
CollectArmor=1
CollectHealSmall=0
CollectHealBig=0
```

| Key | Default | Description |
| :--- | :---: | :--- |
| `Enabled` | `1` | Enable (`1`) or disable (`0`) the plugin |
| `CollectWeapon` | `1` | Auto-collect Weapon crates (green): `1` = auto / `0` = normal pickup |
| `CollectArmor` | `1` | Auto-collect Armor crates (red): `1` = auto / `0` = normal pickup |
| `CollectHealSmall` | `0` | Auto-collect Small Health crates (15%): `1` = auto / `0` = normal pickup |
| `CollectHealBig` | `0` | Auto-collect Large Health crates (30%): `1` = auto / `0` = normal pickup |

## Building from Source

### Prerequisites

- Windows (x64)
- Visual Studio (Desktop development with C++ / MSVC C++17)
- PowerShell

### Build

```powershell
.\build.ps1
```

This builds `build\EDF6AutoLoot.dll`, runs the unit tests (`build\test_codecave.exe`), and verifies the `EML6_Load` DLL export.

## Uninstallation

Remove `Mods\Plugins\EDF6AutoLoot.dll` and `Mods\Plugins\EDF6AutoLoot.ini`.

## Notes

- For online multiplayer, use only in private lobbies where the host and all players share the same mod setup.
- To also manage the field cap for health crates, pair this plugin with [EDF6HealCap](https://github.com/Shunta-Yachi/edf6-healcap).
- Use at your own risk.

## License

[MIT License](LICENSE)
