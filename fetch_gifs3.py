import json
import os
import urllib.request

OUT = r"C:\ProgramData\Windhawk\Engine\ModsWritable\mod-storage\floating-catgirl\gifs"
UA = {
    "User-Agent": "Mozilla/5.0 (Windows NT10.0; Win64; x64) AppleWebKit/537.36 "
    "(KHTML, like Gecko) Chrome131.0 Safari/537.36"
}
SFW_RATINGS = {"g", "s"}


def get_json(url, timeout=45):
    req = urllib.request.Request(url, headers=UA)
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return json.loads(r.read())


def download(url, path):
    req = urllib.request.Request(url, headers=UA)
    with urllib.request.urlopen(req, timeout=90) as r:
        data = r.read()
    with open(path, "wb") as f:
        f.write(data)
    return len(data)


def post_url(src, pid):
    if src == "konachan":
        return f"https://konachan.net/post/show/{pid}"
    if src == "yande":
        return f"https://yande.re/post/show/{pid}"
    return f"https://safebooru.org/index.php?page=post&s=view&id={pid}"


manifest_path = os.path.join(OUT, "gifs_manifest.json")
manifest = {}
if os.path.exists(manifest_path):
    manifest = json.load(open(manifest_path, encoding="utf-8"))

# --- A) tags for gifs that have no manifest entry (fetched by fetch_gifs.py) ---
have = set(f for f in os.listdir(OUT) if f.endswith(".gif"))
missing = sorted(
    f for f in have if f not in manifest
)
print("missing manifest entries:", len(missing))
for name in missing:
    stem = name[:-4]
    if not stem.startswith("safebooru_"):
        continue
    pid = stem.split("_", 1)[1]
    try:
        j = get_json(
            "https://safebooru.org/index.php?page=dapi&s=post&q=index"
            f"&json=1&id={pid}&limit=1"
        )
        if isinstance(j, list) and j:
            p = j[0]
            manifest[name] = {
                "src": "safebooru",
                "id": int(p.get("id", pid)),
                "w": p.get("width", 0),
                "h": p.get("height", 0),
                "tags": p.get("tags", ""),
            }
            print("  tagged", name, "->", manifest[name]["tags"][:70])
    except Exception as e:
        print("  FAIL", name, e)

# --- B) harvest transparent-background animated girl gifs ---
added = 0
MAX_NEW = 30
queries = [
    "transparent_background+animated+1girl",
    "transparent+animated+1girl",
]
for q in queries:
    if added >= MAX_NEW:
        break
    for pid_page in (0, 1):
        if added >= MAX_NEW:
            break
        try:
            j = get_json(
                "https://safebooru.org/index.php?page=dapi&s=post&q=index"
                f"&json=1&tags={q}&limit=100&pid={pid_page}"
            )
        except Exception as e:
            print("query fail", q, e)
            break
        if not isinstance(j, list):
            break
        for p in j:
            if added >= MAX_NEW:
                break
            tags = p.get("tags", "")
            rating = str(p.get("rating", "")).lower()
            if rating in ("q", "e"):
                continue
            if "1girl" not in tags.split():
                continue
            image = p.get("image")
            directory = p.get("directory")
            if not image or not directory:
                continue
            if not image.lower().endswith(".gif"):
                continue
            name = f"safebooru_{p.get('id')}.gif"
            if name in have:
                continue
            url = f"https://safebooru.org/images/{directory}/{image}"
            path = os.path.join(OUT, name)
            try:
                size = download(url, path)
                manifest[name] = {
                    "src": "safebooru",
                    "id": int(p["id"]),
                    "w": p.get("width", 0),
                    "h": p.get("height", 0),
                    "tags": tags,
                }
                have.add(name)
                added += 1
                print(f"  NEW {name} {size//1024}KB  {tags[:70]}")
            except Exception as e:
                print("  dl fail", name, e)
        if not j:
            break

json.dump(manifest, open(manifest_path, "w", encoding="utf-8"), indent=1)
total = len([f for f in os.listdir(OUT) if f.endswith(".gif")])
print(f"ADDED {added} | gifs total {total} | manifest {len(manifest)}")
