# Kawaii Desk Pet

A floating animated anime girl pet for the Windows desktop, built as a
[Windhawk](https://windhawk.net) mod. She hovers above your desktop, gently
bobbing while animating, and cycles through pictures harvested from booru
imageboards.

## Features

- **130 pre-composed animated pictures** (sprite sheets) harvested from
  safebooru, konachan, yande.re and tbib — girls only, SFW by default
- **18 settings**: size, opacity, always-on-top, keep-on-screen, floating
  motion (on/off, amplitude, speed), picture cycling interval, tag filters,
  NSFW toggle (off by default), and five visual effects
- **Effects**: fade-in between pictures, gentle wobble, breathing scale,
  drop shadow, floating hearts — all individually toggleable
- **Tag filtering**: preferred and negative booru tags narrow the pool;
  transparent-background pictures are preferred when enabled
- **Smart placement**: position is remembered across restarts, the pet never
  overflows the screen edge, and size is automatically capped relative to
  the monitor
- **Right-click menu**: next picture, pause, save the picture to
  `Pictures\KawaiiDeskPet`, open its booru page, exit
- **Lightweight**: renders directly into the layered window surface with no
  intermediate copies, only redraws when something actually changed, fixed
  particle pool, one-time tag parsing

## Requirements

- Windows 10/11 (x64)
- [Windhawk](https://windhawk.net) 1.7.3 or newer

## Install

1. Open Windhawk, create a new mod, and paste the contents of
   `kawaii-desk-pet.wh.cpp`.
2. Build and enable the mod.
3. Populate the picture data (see below) and restart Explorer.

`install.ps1` performs a manual machine-local install (registry + DLL +
source) with elevated privileges; `make_sheets.py` regenerates the sprite
sheets.

## Picture data

The mod reads sprite sheets from Windhawk's mod storage:

```
%ProgramData%\Windhawk\Engine\ModsWritable\mod-storage\kawaii-desk-pet\
  gifs\      original GIF files + gifs_manifest.json (tags, source URLs)
  frames\    sprite sheets (PNG) + index.txt
  placement.txt   remembered pet position
```

Regenerate `frames\` after changing the GIF pool:

```
python make_sheets.py
```

`index.txt` lines are pipe-separated:

```
sheet.png|cols|rows|frameW|frameH|frameCount|delays|tags|sourceUrl
```

## Harvesting

| Script | Purpose |
| --- | --- |
| `fetch_gifs.py` | initial safebooru batch |
| `fetch_gifs2.py` | konachan / yande.re / safebooru batch |
| `fetch_gifs3.py` | transparent-background pictures, missing manifest tags |
| `fetch_gifs4.py` | NSFW batch from tbib (tagged `nsfw`, hidden by default) |

All harvesters enforce `1girl` content and skip ratings beyond
questionable/explicit handling described in each script.

## Project layout

```
kawaii-desk-pet.wh.cpp   Windhawk mod source (the actual mod)
make_sheets.py           GIF -> sprite sheet + index builder
fetch_gifs*.py           booru harvesters
install.ps1              elevated local installer
cleanup.ps1              removes a previous install
```

## Author

KiraiEEE
