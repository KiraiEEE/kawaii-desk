# Kawaii Desk

A floating animated anime girl companion for the Windows desktop, built as a
[Windhawk](https://windhawk.net) mod. She hovers above your desktop, gently
bobbing while animating, and cycles through pictures harvested from booru
imageboards.

![Kawaii Desk on the desktop](https://raw.githubusercontent.com/KiraiEEE/kawaii-desk/main/screenshot.png)

## Features

- **130 pre-composed animated pictures** (sprite sheets) harvested from
  safebooru, konachan, yande.re and tbib — girls only, SFW only, plus
  embedded defaults so it works out of the box
- **28 settings**: size, opacity, always-on-top, keep-on-screen, floating
  motion, picture cycling (interval, random/sequential, pause on hover),
  edge snapping, default corner, tag filters, heart color/size/rate,
  fade duration, and five visual effects with intensity controls
- **Effects**: fade-in between pictures, gentle wobble, breathing scale,
  drop shadow, floating hearts — all individually tunable
- **Smart placement**: magnetic edge docking, position remembered across
  restarts, docked pets stay docked through picture switches
- **Right-click menu**: next picture, pause, save the picture to
  `Pictures\KawaiiDesk`, open its booru page, exit
- **Lightweight**: renders directly into the layered window surface, only
  redraws when something changed, fixed particle pool

## Requirements

- Windows 10/11 (x64)
- [Windhawk](https://windhawk.net) 1.7.3 or newer

## Install

1. Open Windhawk, create a new mod, and paste the contents of
   `kawaii-desk.wh.cpp`.
2. Build and enable the mod.

`install.ps1` performs a manual machine-local install (registry + DLL +
source) with elevated privileges; `make_sheets.py` regenerates the sprite
sheets.

## Picture data

The mod reads sprite sheets from Windhawk's mod storage:

```
%ProgramData%\Windhawk\Engine\ModsWritable\mod-storage\kawaii-desk\
  gifs\      original GIF files + gifs_manifest.json (tags, source URLs)
  frames\    sprite sheets (PNG) + index.txt
  placement.txt   remembered pet position
```

Two default sheets are embedded in the mod source and extracted on first
run. Regenerate `frames\` after changing the GIF pool:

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
| `fetch_gifs4.py` | tbib batch (tagged `nsfw`, permanently excluded from the pool) |

All harvesters enforce `1girl` content and skip ratings beyond
questionable/explicit handling described in each script.

## Project layout

```
kawaii-desk.wh.cpp       Windhawk mod source (the actual mod)
make_sheets.py           GIF -> sprite sheet + index builder
fetch_gifs*.py           booru harvesters
install.ps1              elevated local installer
cleanup.ps1              removes a previous install
```

## Author

KiraiEEE
