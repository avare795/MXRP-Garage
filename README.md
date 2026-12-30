# MXRP Garage

A living race-team workshop as the main menu background of **MX Bikes**, with its settings inside the game.

- 3D workshop: work benches, lockers, TV, computers, glass garage door, a field and a yard outside.
- Up to 8 people at work: they tighten bolts, clean the bikes, use the tool carts, push a bike out for a ride and bring it back (dirty).
- **Your own bikes** on the stands: pick pack, model and paint, or an exact copy of the bike selected in the game.
- **Your own gear** in three lockers. By default they hold the gear that comes with the game.
- Time of day and weather outside: PC clock, day, sunset, night or rain.
- Custom mats, logos, locker names, wall texts and TV videos. English and French.
- Paused while you ride: on the track it draws nothing.

No ReShade needed.

## Install

1. Close MX Bikes.
2. Download the zip from [Releases](../../releases) and unzip it.
3. Keep a copy of your own `misc\bg\bg.map` if you have one.
4. Copy the folders of **Copy into MX Bikes** (`plugins`, `misc`) into the game folder and accept to replace.
5. Start the game. Bikes and people appear a few seconds after the menu.

The settings are in the game's settings through **MXB-UI** (separate plugin): settings icon > *MXRP Garage*. Without it the garage works, without settings.

**Small graphics card?** `decor.hd` uses about 700 MB of video memory. Untick "HD decor" in the settings or delete the file (sunset, night and rain need it).

**Uninstall:** delete `plugins\MXRP_Garage.dlo` and `plugins\MXRP_Garage_data`, and put your `bg.map` back.

## What it does on your PC

- Runs inside MX Bikes as a game plugin and hooks its OpenGL drawing calls to add the garage objects.
- Reads your mods folder (bikes, gear, tyres) and your profile to show your bikes. It never changes them.
- Mods locked by their author are not opened; the exact copy only repeats what the game itself is drawing.
- No internet access. Writes only in `plugins\MXRP_Garage_data` (settings and `garage.log`).

## Build

MinGW-w64 (posix threads) with zlib: `bash source/build.sh`. The large data files are in the [`data`](../../tree/data) branch, cut in pieces; the *Build release* workflow joins them. `decor/` holds the Python/Blender scripts that made the workshop, for reference.

## Problems

Open an [issue](../../issues) with `plugins\MXRP_Garage_data\garage.log` and a screenshot. Discord: https://discord.gg/XcEYYrB6CX

Credits and licences: [THIRD-PARTY.md](THIRD-PARTY.md) · Code: [LICENSE.txt](LICENSE.txt)
