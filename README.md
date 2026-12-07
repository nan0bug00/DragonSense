# DragonSense

![DragonSense cover](plugins/en/cover.png)

Gives SkyrimNet NPCs ears for things typically only perceived by the player.

A collection of one-off moments — the kind that happen once in a playthrough and then never again, so almost nobody writes a trigger for them:

- **Dragon roars.** Fight one, or hear one across the valley. A dragon in combat is always classified near; otherwise within 2,000 units is near and anything further is distant, up to 34,000 units. Both distances are configurable.
- **The Greybeards' summons.** Watched from `MQGreybeardCall`'s startup stage, so it narrates when the shout actually plays rather than when the quest ends.
- **Bats.** A colony bursts out of the dark close enough to feel the air move.
- **Ustengrav's tomb.** Stone grinds against stone as something ancient shifts in the dark.

By default one roar in five becomes an authored narration that provokes a reaction now; the rest become a stored event the NPCs can remember later. The one-off moments always narrate.

## Settings

`SKSE/Plugins/DragonSense.ini` sets how far away a roar can be heard, the distance under which it always counts as near, the react-now chance and the cooldowns. Each setting lists its valid range in the file.

With [SKSE Menu Framework](https://www.nexusmods.com/skyrimspecialedition/mods/120352) installed, the same settings are on an in-game page (**DragonSense > Settings**). Changes apply at once, and **Save** writes them to the INI. The page also shows the last roar's distance and what happened to it, which makes dialling in the distance quick. The framework is optional.

## Turning events off

DragonSense raises two SkyrimNet event types, each with its own triggers:

- `dragonsense_dragon` — dragon roars (`dragonsense_dragon_narrate`, `dragonsense_dragon_remember`)
- `dragonsense_world` — the Greybeards' summons, the Bleak Falls bats and Ustengrav (`dragonsense_world_narrate`)

Disable either set of triggers in SkyrimNet to keep only the other.

One mod, one archive: the SKSE plugin plus its SkyrimNet content plugin, which SkyrimNet picks up as an external layer. No ESP.

## Requirements

- Skyrim Special Edition / Anniversary Edition (1.6.x) and SKSE64
- [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444)
- [SkyrimNet](https://www.nexusmods.com/skyrimspecialedition/mods/108752) 0.25 or newer

## Download and install

[Latest release](https://github.com/nan0bug00/DragonSense/releases/latest) — one archive.

Install it with your mod manager. The installer asks which language you want, then places the DLL and that language's plugin. SkyrimNet registers the plugin on start-up with an **External** badge on its Installed Plugins page.

The Hub entry for DragonSense is a listing that links here, since the download has to carry the DLL.

## Languages

English, Russian, Japanese, Portuguese, Spanish, French, German, Italian, Polish, Korean, Vietnamese, Chinese (Simplified), Chinese (Traditional).

Pick one in the installer. To change language later, reinstall the archive and choose again.

## Building

Requires Visual Studio's C++ build tools, CMake and vcpkg.

```
git clone -b ng https://github.com/alandtse/CommonLibVR.git lib/commonlibsse-ng
cmake --preset default
cmake --build build
```

The CommonLibSSE-NG checkout is not committed; clone it into `lib/` and check out the commit the release workflow pins (`COMMONLIB_REF` in `.github/workflows/release.yml`), with `git submodule update --init`. `scripts/build-fomod.ps1` assembles the release archive from `plugins/`.

`scripts/deploy.ps1` deploys to a separate **DragonSense - Test** mod — test builds never touch the stable install. Writing to the stable mod requires `-AllowStable`, which is for release verification only. Enable the test mod and disable the stable one while testing.

## Layout

- `src/` — the SKSE plugin.
- `config/DragonSense.ini` — the default settings, shipped next to the DLL.
- `plugins/<language>/` — SkyrimNet content plugins. All of them go into the archive; the FOMOD installs one.

## Credit

The event-type registration pattern — dispatching `SkyrimNetApi.RegisterEventSchema` through the Papyrus VM, on save load, with `RE::MakeFunctionArguments` — was copied from [AgencyEngine](https://github.com/cleanestpoison/AgencyEngine) by cleanestpoison. Thank you.

The settings page uses the [SKSE Menu Framework](https://github.com/QTR-Modding/SKSE-Menu-Framework-3) SDK header (LGPL-2.1) by QTR-Modding, vendored in `external/SKSEMenuFramework/`. The framework DLL is not redistributed.

## License

The DragonSense source code is MIT. See `LICENSE`.

The released DLL is distributed under GPL-3.0-or-later (`licenses/GPL-3.0.txt`), because it statically links [CommonLibSSE-NG](https://github.com/alandtse/CommonLibVR/tree/ng), which is GPL-3.0-or-later from 2026-08-20. MIT is GPL-compatible, so the source keeps its own license: you can reuse DragonSense's code under MIT. Only the compiled plugin, combined with CommonLibSSE-NG, carries the GPL terms. Each release's source is the matching tag in this repository. The CommonLibSSE-NG commit it builds against is `COMMONLIB_REF` in `.github/workflows/release.yml`.

`external/SKSEMenuFramework/SKSEMenuFramework.h` is QTR-Modding's SDK header and keeps its own license, LGPL-2.1.
