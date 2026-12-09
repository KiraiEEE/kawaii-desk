import json, os, time, urllib.parse, urllib.request

OUT = r"C:\ProgramData\Windhawk\Engine\ModsWritable\mod-storage\floating-catgirl\gifs"
os.makedirs(OUT, exist_ok=True)
UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/126.0 Safari/537.36"
MAX_BYTES = 6 * 1024 * 1024

def fetch_json(url, timeout=45):
    req = urllib.request.Request(url, headers={"User-Agent": UA, "Accept": "application/json"})
    for attempt in range(3):
        try:
            with urllib.request.urlopen(req, timeout=timeout) as r:
                data = r.read()
            if not data.strip():
                return None
            return json.loads(data)
        except Exception as e:
            if attempt == 2:
                print(f"  FAIL {url[:120]} -> {e}", flush=True)
                return None
            time.sleep(2 + 2 * attempt)

candidates = {}

def add(url, info):
    if not url or not url.lower().split("?")[0].endswith(".gif"):
        return
    if url not in candidates:
        candidates[url] = info

def sane(w, h):
    return 64 <= w <= 1280 and 64 <= h <= 1280

# --- Konachan ---
konachan_tags = [
    "animated catgirl rating:safe",
    "animated neko rating:safe",
    "animated cat_ears rating:safe",
    "animated animal_ears rating:safe",
    "animated rating:safe",
    "gif catgirl rating:safe",
    "gif neko rating:safe",
]
for tags in konachan_tags:
    for pid in range(0, 8):
        url = f"https://konachan.net/post.json?tags={urllib.parse.quote(tags)}&limit=100&pid={pid}"
        posts = fetch_json(url)
        if not isinstance(posts, list) or not posts:
            break
        n0 = len(candidates)
        for p in posts:
            if p.get("file_ext") != "gif":
                continue
            if p.get("rating") != "s":
                continue
            w, h = p.get("width") or 0, p.get("height") or 0
            if not sane(w, h):
                continue
            add(p.get("file_url"), {"src": "konachan", "id": p.get("id"), "w": w, "h": h,
                                    "tags": ",".join((p.get("tags") or "").split()[:8])})
        print(f"konachan [{tags}] pid{pid}: +{len(candidates)-n0} (total {len(candidates)})", flush=True)
        if len(posts) < 100:
            break
        time.sleep(1.0)
    time.sleep(1.0)

# --- safebooru (animated meta tag) ---
sb_tags = [
    "animated catgirl", "animated neko", "animated cat_ears", "animated cat",
    "animated animal_ears", "animated", "catgirl", "neko", "cat_ears",
]
for tags in sb_tags:
    deep = tags.startswith("animated")
    pages = 18 if deep else 10
    for pid in range(0, pages):
        url = (f"https://safebooru.org/index.php?page=dapi&s=post&q=index&json=1"
               f"&tags={urllib.parse.quote(tags)}&limit=100&pid={pid}")
        posts = fetch_json(url)
        if not isinstance(posts, list) or not posts:
            break
        n0 = len(candidates)
        for p in posts:
            fu = p.get("file_url") or ""
            w, h = p.get("width") or 0, p.get("height") or 0
            if not sane(w, h):
                continue
            add(fu, {"src": "safebooru", "id": p.get("id"), "w": w, "h": h, "tags": tags})
        print(f"safebooru [{tags}] pid{pid}: +{len(candidates)-n0} (total {len(candidates)})", flush=True)
        if len(posts) < 100:
            break
        time.sleep(0.6)
    time.sleep(0.6)

# --- yande.re (safe only) ---
yd_tags = [
    "cat_ears rating:s", "catgirl rating:s", "neko rating:s",
    "animal_ears rating:s", "animated rating:s",
]
for tags in yd_tags:
    for pid in range(0, 6):
        url = f"https://yande.re/post.json?tags={urllib.parse.quote(tags)}&limit=100&pid={pid}"
        posts = fetch_json(url)
        if not isinstance(posts, list) or not posts:
            break
        n0 = len(candidates)
        for p in posts:
            if p.get("rating") != "s":
                continue
            fu = p.get("file_url") or ""
            w, h = p.get("width") or 0, p.get("height") or 0
            if not sane(w, h):
                continue
            add(fu, {"src": "yandere", "id": p.get("id"), "w": w, "h": h,
                     "tags": ",".join((p.get("tags") or "").split()[:8])})
        print(f"yandere [{tags}] pid{pid}: +{len(candidates)-n0} (total {len(candidates)})", flush=True)
        if len(posts) < 100:
            break
        time.sleep(1.0)
    time.sleep(1.0)

have = set(os.listdir(OUT))
print(f"\nCANDIDATES: {len(candidates)} (already have {len(have)})", flush=True)

downloaded = []
for url, info in candidates.items():
    if len(downloaded) >= 70:
        break
    name = f"{info['src']}_{info.get('id','x')}.gif"
    if name in have:
        continue
    path = os.path.join(OUT, name)
    try:
        req = urllib.request.Request(url, headers={"User-Agent": UA, "Referer": "https://konachan.net/"})
        with urllib.request.urlopen(req, timeout=60) as r:
            data = r.read(MAX_BYTES + 1)
        if len(data) > MAX_BYTES:
            print(f"  skip big {name}", flush=True)
            continue
        if not data.startswith(b"GIF8"):
            print(f"  skip notgif {name}", flush=True)
            continue
        with open(path, "wb") as f:
            f.write(data)
        downloaded.append(name)
        print(f"  OK {name} {len(data)//1024}KB", flush=True)
    except Exception as e:
        print(f"  ERR {name}: {e}", flush=True)
    time.sleep(0.35)

print(f"\nNEW DOWNLOADED: {len(downloaded)}", flush=True)
print(f"TOTAL IN DIR: {len(os.listdir(OUT))}", flush=True)

# update manifest
mf = os.path.join(OUT, "gifs_manifest.json")
try:
    man = json.load(open(mf))
except Exception:
    man = {}
for n in downloaded:
    src, _, rest = n.rpartition("_")
    rid = rest[:-4]
    for u, inf in candidates.items():
        if inf["src"] == src and str(inf.get("id")) == rid:
            man[n] = inf
            break
json.dump(man, open(mf, "w"), indent=1)
print("manifest updated", flush=True)