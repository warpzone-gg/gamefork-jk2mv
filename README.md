<p align="center"><img src="docs/screenshots/saber-duel.jpg" alt="A lightsaber fight on Bespin" width="100%"></p>

# JK2MV Warpzone

Forked from [JK2MV](https://github.com/mvdevs/jk2mv) and [MVSDK](https://github.com/mvdevs/mvsdk) by the JK2MV developers; all credit for the engine and the game code goes to them.

**This repository is AI-led:** it is written and maintained by AI agents. It builds new features on top of JK2MV and MVSDK, and the game is played and distributed through [warpzone.gg](https://warpzone.gg).

Star Wars Jedi Knight II: Jedi Outcast multiplayer on a modern engine, played from your own copy of the game: online with friends through Warpzone rooms, up to four players on one screen, the new Bookends mode, and builds for Linux, Windows, macOS and Android.

> [!IMPORTANT]
> **You need your own copy of Jedi Knight II: Jedi Outcast** ([Steam](https://store.steampowered.com/app/6030/) or [GOG](https://www.gog.com/game/star_wars_jedi_knight_ii_jedi_outcast)). This repository and its releases contain no game data; the game reads the `GameData/base` folder of your copy.
>
> Not affiliated with or endorsed by Lucasfilm, Disney, LucasArts, Raven Software or Activision, nor by the JK2MV or MVSDK developers. Star Wars and Jedi Knight are trademarks of their respective owners.

## What this fork adds

| | |
|---|---|
| **Online through Warpzone** | Host a game from the in-game WARPZONE menu or the Warpzone launcher, friends join by code, invite or the room list. No port forwarding, no server browser: the engine's own netcode runs through the Warpzone room. Public, code-only and friends-only rooms, spectators, a ranked ladder for duels and Bookends. |
| **Bookends** | A free-for-all mode where the first and the final kill of every round must be a human player; bots are fine in between. A wrong kill, or falling to -3 points, loses the round. The scoreboard counts the rounds each player has won. |
| **Split screen** | Up to four players on one screen, each with a controller and a view of their own, offline and in Warpzone rooms. |
| **Controllers** | Game controllers work everywhere, with Xbox, PlayStation and Nintendo button glyphs in the menus and hints. |
| **Android** | An arm64 build with touch controls (move stick, look by dragging, buttons for attack, Force powers and more), or play with a controller. |
| **Warpzone features** | Achievements, replays of every match, friends, settings that follow your Warpzone account, mods (maps and player models) and switching to another Warpzone game without leaving the room. |
| **Six languages** | The fork's own text in English, German, French, Spanish, Russian and Simplified Chinese. |

<p align="center">
  <img src="docs/screenshots/split-screen.jpg" alt="Four players in split screen" width="49%">
  <img src="docs/screenshots/warpzone-menu.jpg" alt="The WARPZONE menu: host or join a game" width="49%">
</p>
<p align="center">
  <img src="docs/screenshots/bookends.jpg" alt="A Bookends match: the HUD line counts the round" width="49%">
</p>

## Install and play

The easy way is the **Warpzone launcher** from [warpzone.gg](https://warpzone.gg): it installs and updates the game, finds your Jedi Outcast (Steam or GOG) or asks for its `GameData` folder, and starts online games.

Or download a package from the [releases](https://github.com/warpzone-gg/gamefork-jk2mv/releases):

| Platform | Package | Start |
|---|---|---|
| Linux x86_64 (and Steam Deck) | `jedi-outcast-<version>-linux-x86_64.tar.gz` | `jedi-outcast/jedi-outcast` |
| Windows x64 | `jedi-outcast-<version>-windows-x64.zip` | `jedi-outcast\jk2mvmp.exe` |
| macOS 11+ (Apple Silicon and Intel) | `jedi-outcast-<version>-macos-universal.tar.gz` | `jedi-outcast/jk2mvmp.app` |
| Android 7+ (arm64) | `jedi-outcast-<version>-android.apk` | asks for the game files on the first start |

Started on its own, the game looks for your copy in the usual Steam folders; set `WARPZONE_DATA_JK2` to your `GameData` folder (or the game folder that contains it) if it lives somewhere else. Settings and saves go to `~/.jk2wz` (Linux), `Documents\jk2wz` (Windows) or `~/Library/Application Support/jk2wz` (macOS).

**macOS, first start:** the app is signed ad hoc but not notarized (there is no Apple developer account behind it). Installed by the Warpzone launcher it starts directly. A downloaded copy needs right-click → *Open* the first time; on macOS 15 open it once, then allow it under *System Settings → Privacy & Security → Open Anyway*.

### Online

In the main menu, **WARPZONE** opens the online page: host a game (mode, map, bots, who may join) or join one by code, from the room list or through a friend. The same works from the console:

```
wz_host [map]      open a room and start a Bookends game (bots fill up)
wz_join <code>     join a room by its code
wz_rooms           list the open rooms
wz_leave           leave the room
```

Players in a room can also join from the Warpzone launcher. Everybody needs their own copy of the game.

## Building

The release workflow ([`.github/workflows/release.yml`](.github/workflows/release.yml)) is the reference: it builds every platform from a tag. Locally:

**Linux** (Debian 12 / Ubuntu 22.04 or newer):

```sh
sudo apt install build-essential cmake ninja-build git curl python3 file libsdl2-dev libgl-dev libasound2-dev libpulse-dev
scripts/build-release.sh linux        # dist/<version>/jedi-outcast-<version>-linux-x86_64.tar.gz
```

**Windows** (cross-built on Linux with MinGW-w64, after the Linux build, which makes the QVMs):

```sh
sudo apt install g++-mingw-w64-x86-64-posix gcc-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64
scripts/build-release.sh windows      # dist/<version>/jedi-outcast-<version>-windows-x64.zip
```

**macOS** (Xcode command line tools and CMake; SDL2 is built from source by the script):

```sh
scripts/build-macos.sh                # dist/<version>/jedi-outcast-<version>-macos-<arch>.tar.gz
```

**Android** (after the Linux build; JDK 17, Android SDK build-tools 34 and platform 34, NDK 27.2.12479018 in `ANDROID_HOME`):

```sh
scripts/build-release.sh android      # dist/<version>/jedi-outcast-<version>-android.apk
```

The build fetches [libwarpzone](https://github.com/warpzone-gg/warpzone) (the Warpzone client library) from a pinned release of the Warpzone platform (`scripts/libwarpzone.sh`). Without it (`-DBuildWarpzone=OFF`, or no package found) the engine builds without online play. The upstream JK2MV build notes are in [README.jk2mv.md](README.jk2mv.md).

### Where things are

- `src/qcommon/net_warpzone.cpp`: online play through Warpzone rooms, game switching, accounts, achievements.
- `src/client/cl_split.cpp`: split screen.
- `src/sys/sys_warpzone.cpp`, `src/sys/sys_android.cpp`, `android/`: the Warpzone edition's paths and the Android app.
- `src/mvsdk/`: MVSDK (game, cgame, ui), vendored as a git subtree, with the Bookends mode (`code/game/g_bookends.c`) and the Warpzone menus (`code/ui/ui_wzmenu.c`).
- `assets/`: the engine's own menus, fonts and icons (no original game data).
- `packaging/warpzone/jedi-outcast.toml`: the game's Warpzone descriptor.

## Contributing

Issues and pull requests are welcome. Bugs that are not about this fork's additions are best reported to [JK2MV](https://github.com/mvdevs/jk2mv/issues) or [MVSDK](https://github.com/mvdevs/mvsdk/issues) directly.

## Licence

GPL-2.0, like JK2MV and MVSDK: see [LICENSE](LICENSE) and [src/mvsdk/LICENSE.txt](src/mvsdk/LICENSE.txt). Our changes are under the same licence. libwarpzone is MIT/Apache-2.0; the fonts for Cyrillic and Chinese text are drawn from Noto Sans SC (SIL Open Font License, `packaging/licenses/`).
