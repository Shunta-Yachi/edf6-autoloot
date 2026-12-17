# EDF6AutoLoot

[日本語](README.md) | English

An **in-mission automatic item collection plugin** for **Earth Defense Force 6** (PC / Steam).  
Simply drop the files into `EDFModLoader`'s `Mods\Plugins` folder to use.

## Features

- Automatically collects dropped **Weapon crates (green)** and **Armor crates (red)** during missions regardless of distance.
- Leaves **Health crates (small / large)** uncollected by default so you only pick them up when approaching them (configurable via INI).
- Uses the game's native pickup sound effects, HUD notifications, and online synchronization.
- Non-conflicting hook location: works both standalone and alongside `Lootmaster.dll`, `Patcher.dll` (`ChangePickupLimits.txt`), and `EDF6HealCap.dll`.

## Requirements

- Earth Defense Force 6 (PC / Steam)
- `EDFModLoader` (`winmm.dll` / `ModLoader.ini`)

## Installation

1. Download and extract the latest ZIP from the **Releases** page (or build from source).
2. Copy the following files into your EDF 6 `Mods\Plugins` folder:
   - `EDF6AutoLoot.dll` (required)
   - `EDF6AutoLoot.ini` (optional; defaults apply if omitted)
   - Destination: `<EDF6 Install Folder>\Mods\Plugins\`

> If `EDF6AutoLoot.ini` is not found in `Mods\Plugins\`, the plugin also checks the EDF 6 root folder as a fallback.

## Verification

After launching the game, **`EDF6AutoLoot.log`** is created in the EDF 6 root folder.  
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
| `CollectWeapon` | `1` | Auto-collect Weapon crates (green): `1` = on / `0` = normal pickup |
| `CollectArmor` | `1` | Auto-collect Armor crates (red): `1` = on / `0` = normal pickup |
| `CollectHealSmall` | `0` | Auto-collect Small Health crates (15%): `1` = on / `0` = normal pickup |
| `CollectHealBig` | `0` | Auto-collect Large Health crates (30%): `1` = on / `0` = normal pickup |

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

Remove `Mods\Plugins\EDF6AutoLoot.dll` (and `EDF6AutoLoot.ini` if present).

## Notes

- For online multiplayer, use only in private lobbies where the host and all players share the same mod setup.
- Can be combined with the companion plugin `EDF6HealCap` if you also want to manage the field cap for health crates.

## License

[MIT License](LICENSE)
