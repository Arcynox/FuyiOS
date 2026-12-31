"""Compila el catálogo local para GTK y la lista permitida de fuyi-instalar."""
from base64 import b64encode
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import sys
from urllib.parse import urlsplit

from PIL import Image
if __package__:
    from . import iconos, tema_iconos
else:
    import iconos, tema_iconos

BASE = Path("config/includes.chroot/usr/local/share/fuyi")
FIELDS = ("nombre", "categoria", "descripcion", "comando", "color")
OPTIONAL = {"detalle", "web", "flathub", "flatpak", "flatpakref", "icono", "orden",
            "recomendada", "desarrollador", "receta"}
FLATPAK_ID = r"[A-Za-z][A-Za-z0-9_-]*(?:[.][A-Za-z0-9_-]+){2,}"
BUILD_PACKAGES = ("cmake", "g++", "gcc", "git", "libc6-dev", "libncurses-dev", "make", "pkg-config")
RECIPE_PROGRAMS = {"make", "cmake"}
RECIPE_PLACEHOLDER = re.compile(r"\{(?:fuente|compilacion|prefijo|jobs)\}")


def https_url(value):
    """Enlace HTTPS absoluto, sin credenciales, puerto ni caracteres inseguros."""
    if not isinstance(value, str) or not value or len(value) > 2048:
        return False
    if any(char.isspace() or char in "\"'<>\\{}|^`" for char in value):
        return False
    if re.search(r"[\x00-\x1f\x7f]", value):
        return False
    try:
        parsed = urlsplit(value)
    except ValueError:
        return False
    if parsed.scheme != "https" or not re.fullmatch(r"[A-Za-z0-9.-]+", parsed.netloc):
        return False
    host = parsed.hostname or ""
    if not host or len(host) > 253:
        return False
    labels = host.split(".")
    if any(not re.fullmatch(r"[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?", part)
           for part in labels):
        return False
    return parsed.path.startswith("/")


def recipe_argument(value, label):
    if not isinstance(value, str) or not value or len(value) > 1024:
        raise ValueError(f"Argumento inválido en {label}")
    if re.search(r"[\x00-\x1f\x7f]", value):
        raise ValueError(f"Argumento inválido en {label}")
    if "{" in RECIPE_PLACEHOLDER.sub("", value) or "}" in RECIPE_PLACEHOLDER.sub("", value):
        raise ValueError(f"Variable desconocida en {label}")
    return value


def recipe_path(value, label):
    if not isinstance(value, str) or not value or len(value) > 256:
        raise ValueError(f"Ruta inválida en {label}")
    if re.search(r"[\x00-\x1f\x7f]", value) or value.startswith(("/", "\\", "~", "-")) or "\\" in value:
        raise ValueError(f"Ruta inválida en {label}")
    path = PurePosixPath(value)
    if path.as_posix() != value or any(part in ("", ".", "..") for part in path.parts):
        raise ValueError(f"Ruta inválida en {label}")
    return value


def normalize_recipe(package, recipe):
    """Receta declarativa: fuente fijada por commit y pasos argv sin shell."""
    if not isinstance(recipe, dict):
        raise ValueError(f"Receta inválida en {package}")
    if set(recipe) - {"repo", "commit", "paquetes", "pasos", "ejecutable", "terminal", "argumentos"}:
        raise ValueError(f"Campo desconocido en la receta de {package}")
    repo = recipe.get("repo")
    if not https_url(repo):
        raise ValueError(f"Repositorio inválido en {package}")
    parsed = urlsplit(repo)
    if parsed.query or parsed.fragment or parsed.path in ("", "/"):
        raise ValueError(f"Repositorio inválido en {package}")
    commit = recipe.get("commit")
    if not isinstance(commit, str) or not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise ValueError(f"Commit inválido en {package}")
    packages = recipe.get("paquetes", [])
    if not isinstance(packages, list) or len(packages) > len(BUILD_PACKAGES):
        raise ValueError(f"Dependencias inválidas en {package}")
    if any(not isinstance(p, str) or p not in BUILD_PACKAGES for p in packages):
        raise ValueError(f"Dependencias inválidas en {package}")
    packages = sorted(set(packages) | {"git"})
    raw_steps = recipe.get("pasos")
    if not isinstance(raw_steps, list) or not 1 <= len(raw_steps) <= 12:
        raise ValueError(f"Pasos inválidos en {package}")
    steps = []
    for raw in raw_steps:
        if not isinstance(raw, list) or not 1 <= len(raw) <= 64:
            raise ValueError(f"Paso inválido en {package}")
        if not isinstance(raw[0], str) or raw[0] not in RECIPE_PROGRAMS:
            raise ValueError(f"Programa no permitido en {package}")
        steps.append([raw[0], *(recipe_argument(arg, package) for arg in raw[1:])])
    executable = recipe_path(recipe.get("ejecutable"), package)
    terminal = recipe.get("terminal", False)
    if type(terminal) is not bool:
        raise ValueError(f"Terminal inválido en {package}")
    arguments = recipe.get("argumentos", [])
    if (not isinstance(arguments, list) or len(arguments) > 32
            or any(not isinstance(arg, str) or not arg or len(arg) > 512
                   or re.search(r"[\x00-\x1f\x7f]", arg) for arg in arguments)):
        raise ValueError(f"Argumentos inválidos en {package}")
    return {"repo": repo, "commit": commit, "paquetes": packages, "pasos": steps,
            "ejecutable": executable, "terminal": terminal, "argumentos": list(arguments)}


def flatpak_reference(value):
    """Referencia .flatpakref HTTPS sin consulta ni fragmento."""
    if not https_url(value) or not value.endswith(".flatpakref"):
        return False
    parsed = urlsplit(value)
    return not parsed.query and not parsed.fragment and parsed.path.endswith(".flatpakref")


def unique(pairs):
    result = dict(pairs)
    if len(result) != len(pairs):
        raise ValueError("Clave repetida en catalogo.json")
    return result


def asset(folder, name):
    if not isinstance(name, str) or Path(name).name != name or not (folder / name).is_file():
        raise ValueError(f"Recurso inválido en {folder}: {name}")
    return folder / name


def compile_store(dest):
    data = json.loads((BASE / "catalogo.json").read_text(), object_pairs_hook=unique)
    originals, _ = iconos.check()
    media = dest / "tienda"
    media.mkdir(parents=True, exist_ok=True)
    if (dest.resolve() != BASE.resolve()):
        shutil.copytree(BASE / "fichas", dest / "fichas", dirs_exist_ok=True)
        shutil.copyfile(BASE / "catalogo.json", dest / "catalogo.json")
    (media / "no-icon.svg").write_text(tema_iconos.framed(None))
    recipes = dest / "recetas"
    shutil.rmtree(recipes, ignore_errors=True)
    recipes.mkdir(parents=True)
    rows = []
    orders = set()
    allowed = []
    for package, app in data.items():
        if not re.fullmatch(r"[a-z0-9][a-z0-9.+-]+", package):
            raise ValueError(package)
        if set(app) - set(FIELDS) - OPTIONAL:
            raise ValueError(f"Campo desconocido en {package}")
        for field in ("detalle", "desarrollador"):
            if field in app and (
                    not isinstance(app[field], str) or not app[field].strip()
                    or re.search(r"[\x00-\x1f]", app[field])):
                raise ValueError(f"{field} inválido en {package}")
        hub = app.get("flathub")
        if hub is not None and not re.fullmatch(FLATPAK_ID, hub):
            raise ValueError(f"ID de Flathub inválido en {package}")
        custom = "flatpak" in app or "flatpakref" in app
        if custom:
            identifier = app.get("flatpak")
            ref = app.get("flatpakref")
            if (not isinstance(identifier, str) or not re.fullmatch(FLATPAK_ID, identifier)
                    or not flatpak_reference(ref) or hub is not None):
                raise ValueError(f"Referencia Flatpak inválida en {package}")
        external = "web" in app
        recipe = None
        if "receta" in app:
            if external or hub is not None or custom or "flatpak" in app or "flatpakref" in app:
                raise ValueError(f"La receta no se combina con enlaces ni Flatpak en {package}")
            if app.get("comando") != "fuyi-receta abrir " + package:
                raise ValueError(f"Comando de receta inválido en {package}")
            recipe = normalize_recipe(package, app["receta"])
            provider = "receta"
        elif external:
            if "comando" in app or not https_url(app["web"]):
                raise ValueError(f"Enlace externo inválido en {package}")
            app["comando"] = app["web"]
            provider = "flatpak" if hub or custom else "web"
        else:
            if custom:
                raise ValueError(f"La referencia Flatpak requiere un enlace web en {package}")
            allowed.append(package)
            provider = "apt"
        values = [app[key] for key in FIELDS]
        if any(not isinstance(v, str) or not v.strip() or re.search(r"[\x00-\x1f]", v) for v in values):
            raise ValueError(f"Datos inválidos en {package}")
        if not re.fullmatch("[a-fA-F0-9]{6}", app["color"]):
            raise ValueError(package)
        order = app.get("orden", 0)
        if type(order) != int or not 0 <= order <= 999999 or order in orders:
            raise ValueError(f"Orden inválido en {package}")
        if order:
            orders.add(order)
        dest_icon = media / (package + ".svg")
        raw = Path("iconos/tienda") / (package + ".png")
        if package in tema_iconos.NAMES:
            dest_icon.write_text(tema_iconos.svg(package))
        elif "icono" in app or package in originals:
            logo = asset(Path("iconos"), app["icono"]) if "icono" in app else originals[package]
            if logo.suffix not in (".png", ".svg"):
                raise ValueError(logo)
            iconos.export(logo, dest_icon)
        else:
            logo = b64encode(raw.read_bytes()).decode() if raw.is_file() else None
            dest_icon.write_text(tema_iconos.framed(logo, app["nombre"], "#"+app["color"]))
        cover = "-"
        # Las portadas sólo usan capturas publicadas para la app destacada.
        shot = BASE / "fichas" / (package + "-0.img")
        if order and shot.is_file():
            cover = package + ".jpg"
            with Image.open(shot) as image:
                image.thumbnail((1200, 800))
                image.convert("RGB").save(media / cover, quality=92)
        recommended = app.get("recomendada", False)
        if type(recommended) != bool:
            raise ValueError(package)
        if recipe is not None:
            record = {"clave": package, "nombre": app["nombre"], "descripcion": app["descripcion"],
                      "categoria": app["categoria"], **recipe}
            (recipes / (package + ".json")).write_text(
                json.dumps(record, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
            (recipes / (package + ".deps")).write_text("".join(p + "\n" for p in recipe["paquetes"]))
        reference = app["flatpakref"] if custom else "-"
        rows.append("\t".join([package, *values, str(order), cover, "1", str(int(recommended)),
                               provider, app.get("flatpak") or hub or "-", reference]))
    if not rows:
        raise ValueError("Catálogo vacío")
    (dest / "paquetes.txt").write_text("".join(key + "\n" for key in allowed))
    (dest / "compilacion.txt").write_text("".join(key + "\n" for key in sorted(BUILD_PACKAGES)))
    (dest / "catalogo.tsv").write_text("\n".join(rows) + "\n")


if __name__ == "__main__":
    compile_store(Path(sys.argv[1]))
