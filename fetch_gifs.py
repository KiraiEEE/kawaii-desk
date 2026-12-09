import json, os, re, sys, time, urllib.parse, urllib.request

OUT = r"C:\ProgramData\Windhawk\Engine\ModsWritable\mod-storage\floating-catgirl\gifs"
FALLBACK = r"C:\Users\KiraiEEE\Desktop\kawaii\catgirl_gifs"
UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) FloatingCatgirlMod/1.0"

for d in (OUT, FALLBACK):
    try:
        os.makedirs(d, exist_ok=True)
    except Exception:
        pass
if not os.access(OUT, os.W_OK):
    OUT = FALLBACK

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
                print(f"  FAIL {url[:110]} -> {e}", flush=True)
                return None
            time.sleep(2 + attempt * 2)

candidates = {}  # url -> info

def add(url, info):
    if not url or not url.lower().split("?")[0].endswith(".gif"):
        return
    if url not in candidates:
        candidates[url] = info

# --- Danbooru (SFW rating:g, filetype gif) ---
for tags in [
    "catgirl filetype:gif rating:g",
    "cat_ears filetype:gif rating:g",
    "neko filetype:gif rating:g",
    "cat_tail filetype:gif rating:g",
    "animal_ears filetype:gif rating:g solo",
]:
    for page in (1, 2):
        url = f"https://danbooru.donmai.us/posts.json?tags={urllib.parse.quote(tags)}&limit=100&page={page}"
        posts = fetch_json(url)
        if not isinstance(posts, list) or not posts:
            break
        n0 = len(candidates)
        for p in posts:
            if p.get("file_ext") != "gif":
                continue
            if p.get("rating") != "g":
                continue
            w, h = p.get("file_width") or 0, p.get("file_height") or 0
            if w > 1280 or h > 1280 or w < 64 or h < 64:
                continue
            add(p.get("file_url"), {"src": "danbooru", "id": p.get("id"), "w": w, "h": h,
                                    "tags": (p.get("tag_string_character") or "")[:80]})
        print(f"danbooru [{tags}] page{page}: +{len(candidates)-n0} (total {len(candidates)})", flush=True)
        if len(posts) < 100:
            break
        time.sleep(1.2)
    time.sleep(1.2)

# --- yande.re (rating s = safe) ---
for tags in ["cat_ears", "catgirl", "neko", "cat_tail"]:
    for pid in (0, 1):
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
            if w > 1280 or h > 1280 or w < 64 or h < 64:
                continue
            add(fu, {"src": "yandere", "id": p.get("id"), "w": w, "h": h,
                     "tags": ",".join((p.get("tags") or "").split()[:6])})
        print(f"yandere [{tags}] pid{pid}: +{len(candidates)-n0} (total {len(candidates)})", flush=True)
        if len(posts) < 100:
            break
        time.sleep(1.2)
    time.sleep(1.2)

# --- safebooru (more tags, gif filter) ---
for tags in ["catgirl", "cat_ears", "neko", "cat_tail", "cat_lover"]:
    for pid in range(0, 6):
        url = f"https://safebooru.org/index.php?page=dapi&s=post&q=index&json=1&tags={urllib.parse.quote(tags)}&limit=100&pid={pid}"
        posts = fetch_json(url)
        if not isinstance(posts, list) or not posts:
            break
        n0 = len(candidates)
        for p in posts:
            fu = p.get("file_url") or ""
            w, h = p.get("width") or 0, p.get("height") or 0
            if w > 1280 or h > 1280 or w < 64 or h < 64:
                continue
            add(fu, {"src": "safebooru", "id": p.get("id"), "w": w, "h": h, "tags": ""})
        print(f"safebooru [{tags}] pid{pid}: +{len(candidates)-n0} (total {len(candidates)})", flush=True)
        if len(posts) < 100:
            break
        time.sleep(0.8)
    time.sleep(0.8)

# --- tbib.net (gelbooru-based, no key) ---
for tags in ["catgirl type:gif rating:general", "cat_ears type:gif rating:general"]:
    for pid in (0, 1):
        url = f"https://tbib.net/index.php?page=dapi&s=post&q=index&json=1&tags={urllib.parse.quote(tags)}&limit=100&pid={pid}"
        posts = fetch_json(url)
        if not isinstance(posts, list) or not posts:
            break
        n0 = len(candidates)
        for p in posts:
            fu = p.get("file_url") or ""
            w, h = p.get("width") or 0, p.get("height") or 0
            if w > 1280 or h > 1280 or w < 64 or h < 64:
                continue
            add(fu, {"src": "tbib", "id": p.get("id"), "w": w, "h": h, "tags": ""})
        print(f"tbib [{tags}] pid{pid}: +{len(candidates)-n0} (total {len(candidates)})", flush=True)
        if len(posts) < 100:
            break
        time.sleep(1.0)
    time.sleep(1.0)

print(f"\nCANDIDATES: {len(candidates)}", flush=True)

# --- download ---
MAX_BYTES = 6 * 1024 * 1024
downloaded = []
for i, (url, info) in enumerate(candidates.items()):
    if len(downloaded) >= 60:
        break
    name = f"{info['src']}_{info.get('id','x')}.gif"
    path = os.path.join(OUT, name)
    if os.path.exists(path) and os.path.getsize(path) > 1000:
        downloaded.append(name)
        continue
    try:
        req = urllib.request.Request(url, headers={"User-Agent": UA, "Referer": "https://safebooru.org/"})
        with urllib.request.urlopen(req, timeout=60) as r:
            data = r.read(MAX_BYTES + 1)
        if len(data) > MAX_BYTES:
            print(f"  skip (too big) {name}", flush=True)
            continue
        if not data.startswith(b"GIF8"):
            print(f"  skip (not gif) {name}", flush=True)
            continue
        with open(path, "wb") as f:
            f.write(data)
        downloaded.append(name)
        print(f"  OK {name} {len(data)//1024}KB", flush=True)
    except Exception as e:
        print(f"  ERR {name}: {e}", flush=True)
    time.sleep(0.4)

print(f"\nDOWNLOADED: {len(downloaded)} -> {OUT}", flush=True)
manifest = [{"file": n, **candidates[[k for k in candidates if n.endswith(f"{candidates[k]['src']}_{candidates[k].get('id','x')}.gif")][0]]} for n in downloaded] if False else downloaded
with open(os.path.join(OUT, "..", "gifs_manifest.json"), "w") as f:
    json.dump({n: next(info for u, info in candidates.items() if n == f"{info['src']}_{info.get('id','x')}.gif") for n in downloaded}, f, indent=1)
print("manifest written", flush=True)