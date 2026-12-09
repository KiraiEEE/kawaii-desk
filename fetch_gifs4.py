import json
import os
import urllib.request

OUT = r"C:\ProgramData\Windhawk\Engine\ModsWritable\mod-storage\floating-catgirl\gifs"
UA = {
    "User-Agent": "Mozilla/5.0 (Windows NT10.0; Win64; x64) AppleWebKit/537.36 "
    "(KHTML, like Gecko) Chrome131.0 Safari/537.36"
}
MAX_NEW = 25
MALE_TAGS = {"1boy", "male", "yaoi", "gay", "shota", "futa", "crossdressing"}
NSFW_RATINGS = {"explicit", "questionable"}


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


manifest_path = os.path.join(OUT, "gifs_manifest.json")
manifest = json.load(open(manifest_path, encoding="utf-8"))
have = set(f for f in os.listdir(OUT) if f.endswith(".gif"))

added = 0
for page in (0, 1, 2):
    if added >= MAX_NEW:
        break
    try:
        j = get_json(
            "https://tbib.org/index.php?page=dapi&s=post&q=index&json=1"
            f"&tags=animated+1girl&limit=100&pid={page}"
        )
    except Exception as e:
        print("query fail", e)
        break
    if not isinstance(j, list) or not j:
        break
    for p in j:
        if added >= MAX_NEW:
            break
        rating = str(p.get("rating", "")).lower()
        if rating not in NSFW_RATINGS:
            continue
        tags = p.get("tags", "")
        tagset = set(tags.split())
        if "1girl" not in tagset:
            continue
        if tagset & MALE_TAGS:
            continue
        image = p.get("image")
        directory = p.get("directory")
        if not image or not directory or not image.lower().endswith(".gif"):
            continue
        name = f"tbib_{p.get('id')}.gif"
        if name in have:
            continue
        urls = [
            f"https://tbib.org/images/{directory}/{image}",
            f"https://tbib.org/{directory}/{image}",
        ]
        path = os.path.join(OUT, name)
        done = False
        for url in urls:
            try:
                size = download(url, path)
                done = True
                break
            except Exception:
                continue
        if not done:
            print("  dl fail", name)
            continue
        nsfw_tags = tags if "nsfw" in tagset else tags + " nsfw"
        manifest[name] = {
            "src": "tbib",
            "id": int(p["id"]),
            "w": p.get("width", 0),
            "h": p.get("height", 0),
            "tags": nsfw_tags,
        }
        have.add(name)
        added += 1
        print(f"  NSFW {name} {size//1024}KB rating={rating} {tags[:60]}")

json.dump(manifest, open(manifest_path, "w", encoding="utf-8"), indent=1)
total = len([f for f in os.listdir(OUT) if f.endswith(".gif")])
print(f"ADDED {added} | gifs total {total} | manifest {len(manifest)}")
