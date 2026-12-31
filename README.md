# TIPS Tracker for GWToolbox++

The TIPS live tracker as a **GWToolbox++ plugin**. It tells the [TIPS run board](https://tips-run.com) which map you
are in and, only if you switch it on, where inside it and which character you are playing. It uses Toolbox's plugin
interface and GWCA; there is no launcher and nothing is injected.

## Install

Requires **GWToolbox++ 8.36** (see "Build and test" below for why the version matters).

1. Download `TipsTracker.dll` from the link on the [tracker guide](https://tips-run.com/tracker.html).
2. Copy it into the `plugins` folder inside your Toolbox data folder. By default that is
   `%USERPROFILE%\Documents\GWToolboxpp\<a folder named after your computer>\plugins\`: open
   `Documents\GWToolboxpp`, go into the folder that contains `GWToolbox.ini`, and use (or create) `plugins` there.
3. Start Guild Wars and Toolbox. If the game is already running, that is fine: use **Refresh** in step 4.
4. In Toolbox open **Settings > Plugins**. Press **Refresh** if `TipsTracker.dll` is not listed, then press
   **Load** next to it. The *TIPS Tracker* window opens; the small checkbox on the same row shows or hides it.
   Toolbox remembers that the plugin is loaded and loads it again next time.

To remove it: press **Unload** in the same place, then delete `TipsTracker.dll` (and `TIPS Tracker.json`, which holds
your saved token, from the same folder).

Toolbox shows its own warning about third-party plugins: ArenaNet does not permit plugins, and they run with the
game's permissions. This DLL is not code-signed.

## If something goes wrong

- **Not listed under Plugins:** the DLL is in the wrong folder (it must be next to your `GWToolbox.ini`'s `plugins`
  folder, not the Toolbox program folder). Press **Refresh**.
- **"Failed to load plugin" in Toolbox's log:** Windows Defender or another antivirus may have blocked the DLL (Toolbox
  says so when it can tell), or your Toolbox is not 8.36. Allow the file, or update Toolbox.
- **"It was not built with this version's plugin SDK":** the DLL is a build for Toolbox 8.34 or older. Get the current one.
- **The plugin list shows "TIPS Tracker - NOT RUNNING: built for Toolbox ...":** your Toolbox is a different release
  from the one this DLL was built for. A mismatched plugin can crash the game, so the tracker switches
  itself off. Get the build for your Toolbox release.
- **"The tracker stopped after an internal error":** it hit a bug and switched itself off instead of taking the game
  down. Unload and load it again, and please report what you were doing, with `TIPS Tracker errors.txt` from your
  `plugins` folder: it says where the error was.
- **"TIPS rejected the token":** make a new token on the site and Save it again; a new token replaces the old one.
- **Nothing on the TIPS map:** check the status line in the window. General tracking needs **Start tracking**; a run
  needs **Start run**. Your position only shows while sharing is on (always on in General tracking).
- **Position check shows no x/y:** you are on a loading screen or have not entered a map yet.

## First use

1. On the TIPS site open **My shop > Live tracking** and make a tracker token.
2. Paste it into the token box and press **Save**. Treat it like a password: it can post as you.
3. **Runner tracking:** press **Refresh** to see your next run, then **Start run** when you set off and **End run**
   when done (the run also ends itself at the route's last map).
   **General tracking:** pick it, then **Start tracking** / **Stop tracking**. This makes your position and zone trail
   public on the TIPS map until you stop, with no run behind it.
4. Optional (runner tracking): tick **Share my position on the map (x/y)**. Off by default.
5. Optional (both modes): tick **Show the character I'm playing**. Off by default. While tracking, TIPS shows that
   character's name instead of your shop's first in-game name: on the map, and during a run wherever the site says
   whom to whisper.
6. *Position check* in the panel shows the map, your x/y and the map bounds, so you can see they move as you walk.

Settings (token, share, show character, mode) are saved by Toolbox in `plugins\TIPS Tracker.json`.

## What it sends

Only between Start and End, over HTTPS to `https://tips-run.com`: the map ID, whether it is a town or explorable, a
random session ID and, if sharing, x/y inside the map (plus a once-a-second trail while sharing). The name of the
character you are playing only if you switch that on; it is not read otherwise. Never an account, party or chat.

## Build and test

Needs Visual Studio 2026 (v18) with the C++ desktop workload, and git. This is an ordinary CMake project: the first
configure downloads the Toolbox source and the libraries it needs into `build\vs`.

```powershell
.\build.ps1 -Target tips_tests -Run                 # the tests (no game needed)
.\build.ps1 -Target TipsTracker -Dist               # builds dist\TipsTracker.dll
.\build.ps1 -Target TipsTracker -Dist -ApiBase https://example.net   # another host
```

`build.ps1` only finds Visual Studio's CMake and calls it. From a Developer PowerShell, or an IDE that reads
`CMakePresets.json`, plain CMake does the same:

```powershell
cmake --preset default
cmake --build --preset release       # the DLL is build\vs\bin\RelWithDebInfo\TipsTracker.dll
ctest --preset release
```

To build from a Toolbox checkout you already have, pass `-ToolboxDir <path>` to `build.ps1`, or
`-DFETCHCONTENT_SOURCE_DIR_TOOLBOX=<full path>` to CMake. CMake remembers its option until you pass it empty.

### Getting a DLL without building

GitHub builds the plugin and runs the tests on every push (`.github/workflows/build.yml`). Open the repository's
**Actions** tab, pick the latest *Build* run, and download **TipsTracker** under Artifacts (kept 30 days; you need to be
signed in to GitHub). Pushing a tag such as `alpha-4` also opens a draft release with the DLL, its SHA-256 and the licence
files, for a maintainer to publish. A weekly check (`toolbox-watch.yml`) opens an issue when Toolbox has a newer release
than the one in `TOOLBOX_VERSION`.

### How it builds

Since 8.35, Toolbox and its plugins meet only through a C interface (`GWToolboxdll/PluginApi.h`), and the plugin looks
up GWCA's functions in the `gwca.dll` Toolbox has loaded. So the compilers may differ: Toolbox uses clang, this plugin
MSVC. Dear ImGui's internals are still shared, so **build it from the source of the Toolbox release it will run on**; the
plugin refuses to run on another. It does not need Toolbox itself built: `CMakeLists.txt` compiles the few Toolbox files a
plugin is made of, and takes Dear ImGui's and GWCA's setup straight from Toolbox.

### Moving to a new Toolbox release

1. Put the release name and its commit in `TOOLBOX_VERSION`.
2. Configure. If Toolbox changed a file whose settings `CMakeLists.txt` repeats, configure stops and names it. Compare
   that file between the two releases, copy over anything that affects plugins (including the glaze and icon header
   versions), then paste the printed fingerprints into `cmake/toolbox_reviewed.txt`.
3. Rebuild, run the tests, and load the DLL in game.

Debug builds (and `-DTIPS_ALLOW_LOCALHOST`) may talk to `http://localhost` for a local TIPS server; release builds are
HTTPS only. To check the transport against a local server (`npm run dev:lite` in the tips-run repo):

```powershell
$env:TIPS_E2E_BASE = "http://localhost:4280"
$env:TIPS_E2E_TOKEN = "tips_trk_dev-token-for-local-testing-only"
.\build.ps1 -Target tips_tests -Run     # live_check_against_a_local_tips_api_when_configured now runs
```

## Layout

- `core/tips/`: the game-free tracker (types, JSON, protocol `Engine`, threaded `Uplink`, `ZoneWatcher`). Unit-tested
  with a fake transport.
- `plugin/`: `TipsTrackerPlugin` (Toolbox glue and panel) and `RestClientTransport` (Toolbox's own `HttpRequest`).
- `tests/`: the tests; `tests/cmake/` covers the Toolbox settings check.
- `cmake/`: that check and the fingerprints it compares with.

## Licence

MIT: see [LICENSE](LICENSE). The built DLL also contains other projects' code; see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
