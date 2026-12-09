# Kawaii Desk Pet

A floating booru GIFs for desktop, built as a
[Windhawk](https://windhawk.net) mod. 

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
