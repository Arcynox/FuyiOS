"""Sincroniza capturas y valoraciones públicas sin ejecutar software de las apps."""
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import re
from urllib.parse import urlparse

from catalogo import BASE, unique
from logos import download
from PIL import Image
from io import BytesIO
from subprocess import CalledProcessError

CACHE = BASE / "fichas"
ERRORS = (OSError, CalledProcessError, ValueError, KeyError, TypeError, Image.DecompressionBombError)


def candidates(key, app, record):
    hub = app.get("flathub")
    if hub:
        try:
            meta = json.loads(download("https://flathub.org/api/v2/appstream/" + hub))
            if meta.get("is_eol"):
                print(key, "fin de soporte")
            else:
                record["autor"] = meta.get("developer_name") or ""
                record["licencia"] = meta.get("project_license") or ""
                for shot in meta.get("screenshots", []):
                    sizes = [s for s in shot.get("sizes", []) if int(s["width"]) >= 480]
                    if sizes:
                        yield min(sizes, key=lambda s: abs(int(s["width"]) - 720))["src"]
        except ERRORS:
            print(key, "sin metadatos de Flathub")
    if "comando" in app:
        try:
            meta = json.loads(download("https://screenshots.debian.net/json/package/" + key))
            for shot in meta["screenshots"][:3]:
                yield shot["screenshot_image_url"]
        except ERRORS:
            print(key, "sin capturas de Debian")


def update(key, app, ratings):
    hub = app.get("flathub", "")
    if not re.fullmatch(r"[a-z0-9][a-z0-9.+-]+", key) or not re.fullmatch(r"[\w.-]*", hub):
        raise ValueError(key)
    dest = CACHE / (key + ".json")
    record = json.loads(dest.read_text()) if dest.exists() else {}
    for appid in ([hub, hub + ".desktop"] if hub else []) + [key + ".desktop"]:
        if appid in ratings:
            scores = ratings[appid]
            record["votos"] = [int(scores["star" + str(i)]) for i in range(1, 6)]
            record["odrs"] = appid
            break
    links = []
    for url in candidates(key, app, record):
        parsed = urlparse(url)
        if parsed.scheme != "https" or parsed.netloc not in ("dl.flathub.org", "screenshots.debian.net"):
            continue
        try:
            raw = download(url)
            with Image.open(BytesIO(raw), formats=["PNG", "JPEG"]) as img:
                if img.width < 360 or img.width * img.height > 12000000:
                    continue
                img.verify()
            (CACHE / f"{key}-{len(links)}.img").write_bytes(raw)
            links.append(url)
            if len(links) == 2:
                break
        except ERRORS:
            continue
    if links:
        record["capturas"] = links
    if record:
        dest.write_text(json.dumps(record, indent=2, ensure_ascii=False) + "\n")
    print(key, len(links), sum(record.get("votos", [])), flush=True)


if __name__ == "__main__":
    CACHE.mkdir(exist_ok=True)
    apps = json.loads((BASE / "catalogo.json").read_text(), object_pairs_hook=unique)
    try:
        ratings = json.loads(download("https://odrs.gnome.org/1.0/reviews/api/ratings", "16777216"))
    except ERRORS:
        ratings = {}
    with ThreadPoolExecutor(5) as workers:
        list(workers.map(lambda k: update(k, apps[k], ratings), apps))
