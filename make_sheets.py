import json
import math
import os

from PIL import Image, ImageSequence

STORAGE = r"C:\ProgramData\Windhawk\Engine\ModsWritable\mod-storage\kawaii-desk-pet"
GIFS = os.path.join(STORAGE, "gifs")
OUT = os.path.join(STORAGE, "frames")
MAXDIM = 300
MAXFRAMES = 80

SOURCE_URLS = {
    "konachan": "https://konachan.net/post/show/{}",
    "yande": "https://yande.re/post/show/{}",
    "tbib": "https://tbib.org/index.php?page=post&s=view&id={}",
    "safebooru": "https://safebooru.org/index.php?page=post&s=view&id={}",
}


def load_manifests():
    entries = {}
    for fn in sorted(os.listdir(GIFS)):
        if not fn.endswith(".json"):
            continue
        try:
            with open(os.path.join(GIFS, fn), encoding="utf-8") as f:
                data = json.load(f)
        except ValueError as e:
            print(f"skip bad manifest {fn}: {e}", flush=True)
            continue
        for name, meta in data.items():
            if isinstance(meta, dict):
                entries[name] = meta
    return entries


def source_url(meta):
    src = meta.get("src")
    pid = meta.get("id")
    template = SOURCE_URLS.get(src)
    if template is None or pid is None:
        return ""
    return template.format(pid)


def normalize_frames(frames, maxdim):
    cw, ch = frames[0].size
    scale = min(1.0, maxdim / max(cw, ch))
    tw, th = max(1, round(cw * scale)), max(1, round(ch * scale))
    out = []
    for fr in frames:
        if fr.size != (cw, ch):
            base = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
            base.paste(fr, (0, 0))
            fr = base
        if scale < 1.0:
            fr = fr.resize((tw, th), Image.LANCZOS)
        out.append(fr)
    return out


def read_frames(path):
    im = Image.open(path)
    frames = []
    delays = []
    for fr in ImageSequence.Iterator(im):
        frames.append(fr.convert("RGBA"))
        d = fr.info.get("duration", im.info.get("duration", 100))
        try:
            d = int(d)
        except (TypeError, ValueError):
            d = 100
        if d < 20:
            d = 100
        delays.append(min(d, 2000))
        if len(frames) >= MAXFRAMES:
            break
    if not frames:
        raise RuntimeError("no frames")
    return frames, delays


def main():
    os.makedirs(OUT, exist_ok=True)
    manifests = load_manifests()
    gifs = sorted(f for f in os.listdir(GIFS) if f.lower().endswith(".gif"))
    entries = []
    errors = 0

    for gi, name in enumerate(gifs):
        try:
            frames, delays = read_frames(os.path.join(GIFS, name))
            frames = normalize_frames(frames, MAXDIM)
            tw, th = frames[0].size
            n = len(frames)
            cols = math.ceil(math.sqrt(n))
            rows = math.ceil(n / cols)
            sheet = Image.new("RGBA", (cols * tw, rows * th), (0, 0, 0, 0))
            for i, fr in enumerate(frames):
                sheet.paste(fr, ((i % cols) * tw, (i // cols) * th))
            sheet_name = name[:-4] + ".png"
            sheet.save(os.path.join(OUT, sheet_name), optimize=False)

            meta = manifests.get(name, {})
            tags = str(meta.get("tags", ""))
            url = source_url(meta)
            delays_field = ",".join(str(d) for d in delays)
            entries.append(
                f"{sheet_name}|{cols}|{rows}|{tw}|{th}|{n}|{delays_field}|{tags}|{url}"
            )
            print(f"[{gi + 1}/{len(gifs)}] {name}: {n}f {tw}x{th}", flush=True)
        except Exception as e:
            errors += 1
            print(f"[{gi + 1}/{len(gifs)}] SKIP {name}: {e}", flush=True)

    with open(os.path.join(OUT, "index.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(entries) + "\n")

    total_mb = sum(
        os.path.getsize(os.path.join(OUT, x)) for x in os.listdir(OUT)
    ) / 1048576
    print(f"\nDONE: {len(entries)} sheets, {errors} errors, {total_mb:.1f} MB", flush=True)


if __name__ == "__main__":
    main()
