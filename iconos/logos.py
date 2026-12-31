"""Actualización opcional de originales. La compilación de la ISO sigue sin depender de la red."""
from concurrent.futures import ThreadPoolExecutor
from io import BytesIO
import json
import re
import subprocess
from pathlib import Path
from PIL import Image

from live.catalogo import BASE
TIENDA = Path(".vm/recursos/tienda")


def download(url, limit="2097152"):
    return subprocess.check_output(["curl", "--proto", "=https", "-fsSL", "--max-time", "15",
                                    "--max-filesize", limit, url])


def fetch(item):
    key, app = item
    identifier = app.get("flathub")
    if not identifier:
        return
    if not re.fullmatch(r"[a-z0-9][a-z0-9.+-]+", key) or not re.fullmatch(r"[\w.-]+", identifier):
        raise ValueError(key)
    try:
        info = json.loads(download("https://flathub.org/api/v2/appstream/" + identifier))
        url = info["icon"]
        if not url.startswith("https://dl.flathub.org/media/"):
            raise ValueError(url)
        raw = download(url)
        with Image.open(BytesIO(raw), formats=["PNG"]) as image:
            if max(image.size) > 1024:
                raise ValueError(image.size)
            image.verify()
        (TIENDA / (key + ".png")).write_bytes(raw)
        print(key, info.get("name"), url)
    except (OSError, subprocess.CalledProcessError, ValueError, KeyError, TypeError) as err:
        print(key, "sin actualizar", err)


if __name__ == "__main__":
    TIENDA.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(5) as pool:
        list(pool.map(fetch, json.loads((BASE / "catalogo.json").read_text()).items()))
