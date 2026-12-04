# The GitHub release page for 0.4.6

The text prepared for the first GitHub release (tag `v0.4.6`, target `main` at `f380068`, title
"Hunter's Workshop 0.4.6"), kept here so it is not lost. The owner publishes the release and uploads
its files: [the new-release page](https://github.com/hamzahskafi/HuntersWorkshop/releases/new?tag=v0.4.6&target=main&title=Hunter%27s%20Workshop%200.4.6).
Leave "Set as a pre-release" unticked: the stable channel and new players follow the latest release.

**Its files**, from the builder's release build of `f380068` (MinGW, LTO), as the launcher's updater
expects them:

| File | Size | SHA-256 |
|---|---|---|
| `HuntersWorkshop-v0.4.6-win64.zip` | 163,913,021 bytes | `e82a095d07d1fc4e13daa1d44f1bb7151d715eb010f51197a4f36119cd60f6d5` |
| `Hunters Workshop.exe` | 76,304,612 bytes | `f503259f6b736d679e528416c99e4de23852962f6bdd3639263f711e6a3e79a7` |
| `package.json` | 57 bytes (`{ "version": "0.4.6", "engine": "hunters-workshop-146" }`) | `8029b9771d21fe5d36b073c18acd88b9143597f9e8ecdcd83dcd4e13594f0f79` |

The performance table rests on the tester's runs of 0.4.6 (`20261128_030936`) and Lantern 0.9.37
(`lantern-20261128_060100`, `_060459`) on the same PC (plan.md, "Lantern 0.9.37 against Hunter's
Workshop, side by side").

## The text

Everything below the line goes into the release's description, then the checksums block if wanted.

---

> *"A hunter must hunt."*

**Bloodborne, running natively on your Windows PC.** This is the first Hunter's Workshop release on GitHub: a launcher and an engine in one download, forked from [Lantern Engine](https://github.com/Awakenchan/LanternEngine) 0.9.37. The game's own code runs directly on your CPU, and its graphics run on your graphics card through Vulkan.

> [!IMPORTANT]
> **No game files are included.** You need your own copy of Bloodborne (CUSA03173) with update 1.09, dumped from your own PS4. This project is not affiliated with Sony Interactive Entertainment or FromSoftware.

## 🌕 Up to 33% faster than Lantern 0.9.37

Lantern 0.9.37, the version Hunter's Workshop forked from, against Hunter's Workshop 0.4.6. Both ran on the same PC with the same save, in the lamp-lit hall of Iosefka's Clinic (the heaviest scene in our tests) and a third spot:

| | Lantern 0.9.37 | Hunter's Workshop 0.4.6 | |
|---|---|---|---|
| The lamp-lit hall | 177 FPS | 235 FPS | **+33%** |
| A busier view of it | 162 FPS | 204 FPS | **+26%** |
| A third spot | 197 FPS | 227 FPS | **+15%**\* |

*RX 9070 XT, i5-14600KF, 1920x1080 with FSR 4 at native resolution, uncapped. Lantern's figures are averaged over two runs that agree within 1 FPS. \*Lantern's view there had about 10% fewer draws, so that row is approximate. Of the gain, 0.4.6 alone added +14% and +9% over 0.4.5, with 5-10% lower CPU use.*

## 🩸 What you get

- **Any frame rate:** 30 (as on PS4), 60, 90, 120, 144 or 240 FPS, or uncapped. It's built on Kyo's 60 FPS++, and physics, cloth and animation keep the game's speed at every rate.
- **DLSS, AMD FSR 4.1 and OptiScaler:** DLSS on NVIDIA RTX cards, and FSR 4.1 on Radeon RX 6000 and newer. OptiScaler works on any graphics card.
- **HDR, widescreen and live graphics settings:** anti-aliasing, ambient occlusion, shadow distance, bloom, fog, colour and more, changed while you play.
- **Plays like a PC game:** keyboard and mouse, with a mouse camera that turns like Dark Souls III's and a flick to switch your lock-on target. The game's System menu gets PC pages, and there's an in-game settings menu (F1, or L3 + R3).
- **The Old Hunters,** online and co-op through [The Hunter's Dream](https://thehuntersdream.com), and a free camera for screenshots.
- **The workshop:** mods, the community's game patches, cheats, trophies and save backups every 10 minutes.
- **A launcher that looks after you:** 13 languages, a setup guide that checks your game files, and it updates itself. After a crash, the next start runs in safe mode.
- **A splash screen** with the game's own art while it starts, so you can see shaders being built.

## 🛠️ Fixes that started here

- **No stutter after loading screens.** Textures are built while the loading screen is up, not in the first frames after it, which used to take 40-73 ms.
- **Shaders ready before you play.** 1,536 ready-made shader setups ship with the game and are prepared for your graphics card, AMD or NVIDIA, at the first start. Your shader cache survives updates and a new graphics card.
- **The engine stopped spying on the game's memory.** It used to watch the game's memory page by page, interrupting the game about 911 times a second. Now it's about once a second, because the engine follows what the game says it's doing.
- **No wasted work on the graphics card.** It skips draws that change nothing, and does the lamps' shadows and the game's copies in far fewer steps.
- **The camera at the PS4's pace.** Above 30 FPS, lock-on's swing and the camera's chase used to move faster than on the PS4. Now they match at every frame rate.
- **Capes and coats move as on the PS4** at 60 FPS and above. Before, some of the cloth's stiffness never applied and it settled half as fast. This builds on bbport's find.
- **Cleaner upscaling.**
  - No ghosting carried over from the last shot after a cutscene cut.
  - DLAA works the way NVIDIA specifies.
  - There's enough motion data for busy streets.
  - FSR comes straight from AMD.
- **One sharpening slider** that means the same under every upscaler, and no more flaring around bright lights.
- **Uncapped really is uncapped,** and 144 and 240 FPS hold steady.

Everything new in this release is in the [full release notes](https://github.com/hamzahskafi/HuntersWorkshop/blob/main/engine/docs/release-notes-0.4.6.md).

## 🕯️ Install

1. Download **`HuntersWorkshop-v0.4.6-win64.zip`** below and extract it to a folder of its own.
2. Run **`Hunters Workshop.exe`** and pick your game folder (the one that contains `eboot.bin`).
3. Press **Play**.

You need 64-bit Windows 10 or 11 and a graphics card with an up-to-date Vulkan driver. Your settings, saves and mods stay in the package folder through updates. This release's final runs were on an AMD RX 9070 XT, and NVIDIA was tested earlier on an RTX 3070 Ti.

## 🐛 Found a bug?

[Open an issue](https://github.com/hamzahskafi/HuntersWorkshop/issues) and attach the newest log from the `logs` folder. It names your graphics card, driver and settings.

## 🗝️ Credits

Hunter's Workshop stands on the work of many hunters:

- **[Lantern Engine](https://github.com/Awakenchan/LanternEngine)** by Awaken: the project Hunter's Workshop started from, and the community shader catalogs.
- **[DarkIzuku/bloodborne_pc](https://github.com/DarkIzuku/bloodborne_pc)**, **[bbport](https://github.com/deadinside28/bloodborne_pc)** by deadinside28, and **[shadPS4](https://github.com/shadps4-emu/shadPS4)**, the foundations under Lantern.
- **[bbhost](https://github.com/droogie/bbhost)** by droogie: PC controls, the frame-rate corrections, co-op fixes and much more.
- **[The Hunter's Dream](https://thehuntersdream.com):** the online servers.
- **The Bloodborne modding community:** Kyo (60 FPS++ and most of the game patches), Lance McDonald, auser1337, illusion, Whitehawkx, emoose, Dasaav, bloo, Imedved, Foxy Hooligans, stagvant and yogesh1239.
- **Fixes from** IFreemz, AwesomeObserver, Supermedo, ayozetr, 0xCydral, Lena Różalska, EthanBlazkowicz and GHusr-y5, and the trophy list from pyL1nx.
- **Built with** AMD's FSR SDK, NVIDIA DLSS, FFmpeg, Dear ImGui, LibAtrac9, SDL_GameControllerDB and WPF-UI.

The [full credits](https://github.com/hamzahskafi/HuntersWorkshop#credits) say who made what. Licensed under the GPL, version 3 or later.

*May you find your worth in the waking world.*

**Checksums (SHA-256)**
- `HuntersWorkshop-v0.4.6-win64.zip`: `e82a095d07d1fc4e13daa1d44f1bb7151d715eb010f51197a4f36119cd60f6d5`
- `Hunters Workshop.exe`: `f503259f6b736d679e528416c99e4de23852962f6bdd3639263f711e6a3e79a7`
- `package.json`: `8029b9771d21fe5d36b073c18acd88b9143597f9e8ecdcd83dcd4e13594f0f79`
