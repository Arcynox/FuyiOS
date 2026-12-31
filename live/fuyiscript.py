#!/usr/bin/python3
"""Fuyiscript experimental: suma apps al catálogo y descarga sus recursos.

Los archivos `.fyscript` describen una aplicación con bloques en mayúsculas
como [APP_NAME], [INSTALL], [APP_ICON], [APP_PHOTOS] y [COMMANDS]. La
herramienta vive en el equipo anfitrión, valida todo antes de escribir y no
se instala en la ISO.
"""
from __future__ import annotations

import argparse
from dataclasses import dataclass, field
from io import BytesIO
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
from typing import Callable, Iterable
from urllib.parse import quote, unquote, urlsplit
import uuid

from PIL import Image, UnidentifiedImageError

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_BASE = ROOT / "config/includes.chroot/usr/local/share/fuyi"
DEFAULT_CATALOG = DEFAULT_BASE / "catalogo.json"
DEFAULT_ICONS = ROOT / ".vm/recursos/tienda"
DEFAULT_FICHAS = DEFAULT_BASE / "fichas"
DEFAULT_FUENTES = ROOT / "fuentes"

PACKAGE = re.compile(r"[a-z0-9][a-z0-9.+-]+")
COLOR = re.compile(r"[0-9A-Fa-f]{6}")
FLATPAK_ID = re.compile(r"[A-Za-z][A-Za-z0-9_-]*(?:\.[A-Za-z0-9_-]+){2,}")
CONTROL = re.compile(r"[\x00-\x1f\x7f]")
SCHEME = re.compile(r"^[A-Za-z][A-Za-z0-9+.-]*:")
GITHUB_ASSET = re.compile(
    r"^github:([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+)(?:@([A-Za-z0-9_.-]+))?/([^\s?#]+)$")
GITHUB_REPO = re.compile(
    r"^(?:github:)?([A-Za-z0-9_.-]+)/([A-Za-z0-9_.-]+)(?:@([A-Za-z0-9_][A-Za-z0-9._/-]*))?$")
GIT_REF = re.compile(r"[A-Za-z0-9_][A-Za-z0-9._/-]*")
HEADER = re.compile(r"^\s*\[([A-Za-z0-9_]+)\]\s*(.*?)\s*$")
ENTRY = re.compile(r"^([A-Za-z_]+)\s*[:=]\s*(.+)$")
ALIASES = {"APP_REQUIREMENTS": "APP_REQUIEREMENTS", "SYSTEM_REQUIREMENTS": "SYSTEM_REQ",
           "APP_CAPTURES": "APP_PHOTOS"}
COMPAT_ALIASES = {"APP_DESCRIPTION": "APP_BIO", "APP_DEVELOPER": "APP_DEV_NAME"}

SCALARS = {
    "APP_ID", "APP_NAME", "APP_BIO", "APP_DETAIL", "APP_DEV_NAME", "APP_CATEGORY",
    "APP_COLOR", "APP_ORDER", "APP_RECOMMENDED", "SYSTEM_REQ", "APP_REQUIEREMENTS",
}
LISTS = {"APP_ICON", "APP_PHOTOS", "INSTALL", "COMMANDS"}
ALLOWED = SCALARS | LISTS
INSTALL_KEYS = {
    "apt": "apt", "paquete": "apt", "package": "apt",
    "comando": "comando", "command": "comando",
    "web": "web", "sitio": "web", "flathub": "flathub", "flatpak": "flatpak",
    "flatpakref": "flatpakref",
}
COMMANDS = {
    "download": "download", "descargar": "download", "bajar": "download",
    "git": "git", "clonar": "git",
    "github": "github", "proyecto": "github",
}
MAX_ICON = 4 * 1024 * 1024
MAX_PHOTO = 16 * 1024 * 1024
MAX_ARCHIVE = 64 * 1024 * 1024
MAX_EXTRACTED = 256 * 1024 * 1024
MAX_MEMBERS = 20000
MAX_SCRIPT = 256 * 1024
MAX_PHOTOS = 8


class FuyiscriptError(ValueError):
    pass


@dataclass
class AppSpec:
    key: str
    entry: dict
    ficha: dict = field(default_factory=dict)
    dev: str = ""
    icon: str | None = None
    photos: list[str] = field(default_factory=list)
    commands: list[dict] = field(default_factory=list)
    script_dir: Path | None = None


def fail(message: str) -> None:
    raise FuyiscriptError(message)


def clean(value: str, label: str) -> str:
    value = value.strip()
    if not value:
        fail(f"{label} no puede estar vacío")
    if CONTROL.search(value):
        fail(f"{label} contiene caracteres de control")
    return value


def validate_url(value: str, label: str) -> str:
    value = clean(value, label)
    if len(value) > 2048:
        fail(f"{label}: URL demasiado larga")
    if any(char.isspace() or char in "\"'<>\\{}|^`" for char in value):
        fail(f"{label}: URL inválida")
    try:
        parsed = urlsplit(value)
    except ValueError:
        fail(f"{label}: URL inválida")
    if parsed.scheme != "https" or not re.fullmatch(r"[A-Za-z0-9.-]+", parsed.netloc):
        fail(f"{label}: solo se admiten enlaces HTTPS sin credenciales ni puerto")
    host = parsed.hostname or ""
    if (not host or len(host) > 253
            or any(not re.fullmatch(r"[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?", part)
                   for part in host.split("."))):
        fail(f"{label}: dominio inválido")
    if not parsed.path.startswith("/"):
        fail(f"{label}: la URL debe incluir una ruta que empiece con /")
    return value


def validate_ref(value: str, label: str) -> str:
    value = clean(value, label)
    if (not GIT_REF.fullmatch(value) or value.startswith(("-", "."))
            or value.endswith(("/", ".")) or ".." in value or "//" in value
            or value.endswith(".lock") or "@{" in value):
        fail(f"{label}: referencia inválida ({value})")
    return value


def validate_dest(value: str, label: str) -> str:
    value = clean(value, label)
    if value.startswith(("/", "\\", "~", "-")) or "\\" in value:
        fail(f"{label}: el destino debe ser relativo a la carpeta de la app")
    path = PurePosixPath(value)
    if (path.is_absolute() or not path.parts or path.as_posix() in (".", "..")
            or any(part in ("", ".", "..") for part in path.parts)):
        fail(f"{label}: destino inválido ({value})")
    return path.as_posix()


def _github_parts(owner: str, repo: str, label: str) -> None:
    for part in (owner, repo):
        if part in (".", "..") or not re.fullmatch(r"[A-Za-z0-9_.-]+", part):
            fail(f"{label}: repositorio inválido")


def github_asset(source: str, label: str) -> str:
    if len(source) > 2048 or CONTROL.search(source):
        fail(f"{label}: recurso de GitHub inválido")
    match = GITHUB_ASSET.fullmatch(source)
    if not match:
        fail(f"{label}: usá github:owner/repo@rama/ruta o github:owner/repo/ruta")
    owner, repo, ref, path = match.groups()
    _github_parts(owner, repo, label)
    ref = validate_ref(ref, label) if ref else "HEAD"
    parts = path.split("/")
    if any(part in ("", ".", "..") or "\\" in part for part in parts):
        fail(f"{label}: ruta de GitHub inválida")
    encoded = "/".join(quote(part, safe="-._~") for part in parts)
    return f"https://raw.githubusercontent.com/{owner}/{repo}/{quote(ref, safe='')}/{encoded}"


def is_github_asset(source: str) -> bool:
    return source.startswith("github:")


def source_kind(source: str) -> str:
    if is_github_asset(source):
        return "github"
    if SCHEME.match(source) or source.startswith("//"):
        return "url"
    return "local"


def validate_source(source: str, label: str, script_dir: Path | None = None) -> str:
    source = clean(source, label)
    if len(source) > 2048:
        fail(f"{label}: origen demasiado largo")
    kind = source_kind(source)
    if kind == "github":
        github_asset(source, label)
        return source
    if kind == "url":
        validate_url(source, label)
        return source
    if script_dir is not None:
        path = Path(source)
        if not path.is_absolute():
            path = script_dir / path
        if not path.is_file():
            fail(f"{label}: no existe el archivo local {source}")
    return source


def parse_github_repo(value: str, label: str) -> tuple[str, str, str | None]:
    match = GITHUB_REPO.fullmatch(clean(value, label))
    if not match:
        fail(f"{label}: usá owner/repo@rama o github:owner/repo@rama")
    owner, repo, ref = match.groups()
    _github_parts(owner, repo, label)
    if ref is not None:
        validate_ref(ref, label)
    return owner, repo, ref


def parse_git_source(value: str, label: str) -> tuple[str, str | None, str]:
    value = clean(value, label)
    if value.startswith("github:"):
        if "#" in value:
            fail(f"{label}: no combines github: con #referencia")
        owner, repo, ref = parse_github_repo(value, label)
        return f"https://github.com/{owner}/{repo}.git", ref, repo

    url, ref = value, None
    if "#" in value:
        if value.count("#") != 1:
            fail(f"{label}: usá una sola referencia con #")
        url, ref = value.split("#", 1)
        ref = validate_ref(ref, label)
    if url.startswith("https://"):
        validate_url(url, label)
        path = urlsplit(url).path.rstrip("/")
        name = unquote(path.rsplit("/", 1)[-1])
        name = name[:-4] if name.endswith(".git") else name
        if not name or name in (".", "..") or any(char in name for char in "/\\"):
            fail(f"{label}: no se pudo deducir el nombre del repositorio")
        return url, ref, name
    fail(f"{label}: usá una URL HTTPS o github:owner/repo@rama")


def default_download_name(source: str) -> str:
    if is_github_asset(source):
        target = github_asset(source, "recurso")
    elif source_kind(source) == "url":
        target = source
    else:
        target = ""
    if target:
        segment = urlsplit(target).path.rstrip("/").rsplit("/", 1)[-1]
        name = unquote(segment)
    else:
        name = Path(source).name
    if not name or name in (".", "..") or any(char in name for char in "/\\") or CONTROL.search(name):
        return "archivo"
    return name


def parse_recommended(value: str, label: str) -> bool:
    lowered = value.strip().casefold()
    if lowered in ("true", "si", "sí", "yes", "1", "verdadero"):
        return True
    if lowered in ("false", "no", "0", "falso"):
        return False
    fail(f"{label}: usá true o false")


def parse_install(blocks: dict[str, list[tuple[int, str]]], label: str) -> dict:
    entries: dict[str, tuple[int, str]] = {}
    for lineno, line in blocks.get("INSTALL", []):
        match = ENTRY.fullmatch(line)
        if not match:
            fail(f"{label}:{lineno}: en [INSTALL] usá clave: valor")
        raw_key, value = match.groups()
        key = INSTALL_KEYS.get(raw_key.casefold())
        if not key:
            fail(f"{label}:{lineno}: opción de instalación desconocida ({raw_key})")
        if key in entries:
            fail(f"{label}:{lineno}: opción repetida en [INSTALL] ({raw_key})")
        entries[key] = (lineno, clean(value, f"{label}:{lineno} [INSTALL] {raw_key}"))
    if not entries:
        fail(f"{label}: falta el bloque [INSTALL] con un método de instalación")

    inst = {key: value for key, (_, value) in entries.items()}
    where = {key: lineno for key, (lineno, _) in entries.items()}

    def bad(key: str, message: str) -> None:
        fail(f"{label}:{where[key]}: {message}")

    if "apt" in inst and not PACKAGE.fullmatch(inst["apt"]):
        bad("apt", "nombre de paquete APT inválido")
    if "flathub" in inst and not FLATPAK_ID.fullmatch(inst["flathub"]):
        bad("flathub", "ID de Flathub inválido")
    if "flatpak" in inst and not FLATPAK_ID.fullmatch(inst["flatpak"]):
        bad("flatpak", "ID de Flatpak inválido")
    if "comando" in inst and len(inst["comando"]) > 500:
        bad("comando", "el comando es demasiado largo")
    if "web" in inst:
        validate_url(inst["web"], f"{label}:{where['web']} [INSTALL] web")
    if "flatpakref" in inst:
        reference = validate_url(inst["flatpakref"], f"{label}:{where['flatpakref']} [INSTALL] flatpakref")
        parsed_ref = urlsplit(reference)
        if (not reference.endswith(".flatpakref") or parsed_ref.query or parsed_ref.fragment
                or not parsed_ref.path.endswith(".flatpakref")):
            bad("flatpakref", "la referencia debe terminar en .flatpakref")

    custom = "flatpak" in inst or "flatpakref" in inst
    web = "web" in inst
    debian = "apt" in inst or "comando" in inst
    if custom:
        if not web or "flatpak" not in inst or "flatpakref" not in inst or debian or "flathub" in inst:
            fail(f"{label}: el Flatpak propio requiere web, flatpak y flatpakref, sin comando, apt ni flathub")
        return inst
    if web:
        if debian:
            fail(f"{label}: web no se combina con comando ni apt")
        return inst
    if "flathub" in inst and not debian:
        fail(f"{label}: Flathub necesita web para ser una app externa o comando para usar APT")
    if not debian:
        fail(f"{label}: [INSTALL] necesita apt/comando, web o flatpakref")
    return inst


def parse_script(path: str | Path) -> AppSpec:
    path = Path(path)
    if path.suffix != ".fyscript":
        fail(f"{path}: los archivos de Fuyiscript deben usar la extensión .fyscript")
    if not path.is_file():
        fail(f"{path}: no existe")
    try:
        raw = path.read_bytes()
    except OSError as error:
        fail(f"{path}: no se pudo leer ({error})")
    if len(raw) > MAX_SCRIPT:
        fail(f"{path}: el script supera {MAX_SCRIPT} bytes")
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError as error:
        fail(f"{path}: no es UTF-8 ({error})")
    return parse_text(text, path.stem, path.parent, str(path))


def parse_text(text: str, key_hint: str | None = None, script_dir: Path | None = None,
               label: str = "<fuyiscript>") -> AppSpec:
    if text.startswith("\ufeff"):
        text = text[1:]
    blocks: dict[str, list[tuple[int, str]]] = {}
    current: str | None = None
    for lineno, raw_line in enumerate(text.splitlines(), 1):
        stripped = raw_line.strip()
        if not stripped or stripped.startswith("//"):
            continue
        if stripped.startswith("#") and not (
                current == "APP_COLOR" and re.fullmatch(r"#[0-9A-Fa-f]{6}", stripped)):
            continue
        header = HEADER.match(raw_line)
        if header:
            raw_name, inline = header.groups()
            name = raw_name.upper()
            name = ALIASES.get(name, COMPAT_ALIASES.get(name, name))
            if name not in ALLOWED:
                fail(f"{label}:{lineno}: bloque desconocido [{raw_name}]")
            if name in blocks:
                fail(f"{label}:{lineno}: bloque repetido [{raw_name}]")
            blocks[name] = []
            current = name
            if inline:
                blocks[name].append((lineno, inline.strip()))
            continue
        if current is None:
            fail(f"{label}:{lineno}: el contenido debe ir después de un bloque [NOMBRE]")
        blocks[current].append((lineno, stripped))

    def scalar(name: str, required: bool = False, limit: int = 2000) -> str | None:
        if name not in blocks:
            if required:
                fail(f"{label}: falta el bloque [{name}]")
            return None
        value = " ".join(line for _, line in blocks[name]).strip()
        if not value:
            fail(f"{label}:{blocks[name][0][0] if blocks[name] else 0}: el bloque [{name}] está vacío")
        if len(value) > limit:
            fail(f"{label}: [{name}] supera {limit} caracteres")
        return clean(value, f"{label} [{name}]")

    raw_key = scalar("APP_ID", limit=128) or key_hint
    if not raw_key or len(raw_key) > 128 or not PACKAGE.fullmatch(raw_key):
        fail(f"{label}: clave inválida ({raw_key or 'vacía'}); usá minúsculas, números, punto, + o -")
    key = raw_key
    name = scalar("APP_NAME", True, 120)
    bio = scalar("APP_BIO", True, 400)
    category = scalar("APP_CATEGORY", True, 60)
    raw_color = scalar("APP_COLOR", True, 7)
    if raw_color.startswith("#"):
        raw_color = raw_color[1:]
    if not COLOR.fullmatch(raw_color):
        fail(f"{label}: [APP_COLOR] debe ser hexadecimal de 6 dígitos")
    color = raw_color.upper()
    detail = scalar("APP_DETAIL", limit=4000)
    dev = scalar("APP_DEV_NAME", limit=160) or ""
    sistema = scalar("SYSTEM_REQ", limit=1000)
    requisitos = scalar("APP_REQUIEREMENTS", limit=1000)

    order: int | None = None
    if "APP_ORDER" in blocks:
        raw_order = scalar("APP_ORDER", True, 6)
        if not re.fullmatch(r"[0-9]{1,6}", raw_order) or not 0 <= int(raw_order) <= 999999:
            fail(f"{label}: [APP_ORDER] debe ser un entero entre 0 y 999999")
        order = int(raw_order)
    recommended: bool | None = None
    if "APP_RECOMMENDED" in blocks:
        recommended = parse_recommended(scalar("APP_RECOMMENDED", True, 12), f"{label} [APP_RECOMMENDED]")

    install = parse_install(blocks, label)
    if "apt" in install:
        if install["apt"] != key:
            fail(f"{label}: al instalar con APT la clave ({key}) debe coincidir con apt ({install['apt']})")
        install.setdefault("comando", install["apt"])

    icon = None
    if "APP_ICON" in blocks:
        sources = [line for _, line in blocks["APP_ICON"]]
        if len(sources) != 1:
            fail(f"{label}: [APP_ICON] admite una sola fuente")
        icon = validate_source(sources[0], f"{label} [APP_ICON]", script_dir)

    photos: list[str] = []
    if "APP_PHOTOS" in blocks:
        if not blocks["APP_PHOTOS"]:
            fail(f"{label}: [APP_PHOTOS] está vacío")
        if len(blocks["APP_PHOTOS"]) > MAX_PHOTOS:
            fail(f"{label}: [APP_PHOTOS] admite hasta {MAX_PHOTOS} capturas")
        for lineno, line in blocks["APP_PHOTOS"]:
            photos.append(validate_source(line, f"{label}:{lineno} [APP_PHOTOS]", script_dir))

    commands: list[dict] = []
    destinations: list[str] = []
    for lineno, line in blocks.get("COMMANDS", []):
        if "->" in line:
            if line.count("->") != 1:
                fail(f"{label}:{lineno}: usá una sola flecha -> en [COMMANDS]")
            left, dest = line.split("->", 1)
            dest = validate_dest(dest, f"{label}:{lineno} destino")
        else:
            left, dest = line, None
        parts = left.strip().split(None, 1)
        if len(parts) != 2:
            fail(f"{label}:{lineno}: comando incompleto en [COMMANDS]")
        verb = parts[0].casefold()
        if verb.endswith(":"):
            verb = verb[:-1]
        argument = parts[1].strip()
        kind = COMMANDS.get(verb)
        if not kind:
            fail(f"{label}:{lineno}: comando desconocido ({parts[0]})")
        if kind == "download":
            if source_kind(argument) != "local" and any(char.isspace() for char in argument):
                fail(f"{label}:{lineno}: el origen del comando no puede tener espacios")
            validate_source(argument, f"{label}:{lineno} [COMMANDS] download", script_dir)
            dest = validate_dest(dest or default_download_name(argument), f"{label}:{lineno} destino")
            command = {"kind": "download", "source": argument, "dest": dest}
        elif kind == "git":
            if any(char.isspace() for char in argument):
                fail(f"{label}:{lineno}: el origen del comando no puede tener espacios")
            url, ref, default = parse_git_source(argument, f"{label}:{lineno} [COMMANDS] git")
            dest = validate_dest(dest or default, f"{label}:{lineno} destino")
            command = {"kind": "git", "url": url, "ref": ref, "dest": dest}
        else:
            if any(char.isspace() for char in argument):
                fail(f"{label}:{lineno}: el origen del comando no puede tener espacios")
            owner, repo, ref = parse_github_repo(argument, f"{label}:{lineno} [COMMANDS] github")
            dest = validate_dest(dest or repo, f"{label}:{lineno} destino")
            command = {"kind": "github", "repo": f"{owner}/{repo}", "ref": ref, "dest": dest}
        parts_dest = PurePosixPath(dest).parts
        for previous in destinations:
            parts_previous = PurePosixPath(previous).parts
            shorter, longer = sorted((parts_dest, parts_previous), key=len)
            if longer[:len(shorter)] == shorter:
                fail(f"{label}:{lineno}: los destinos {previous} y {dest} se superponen")
        destinations.append(dest)
        commands.append(command)

    entry: dict = {"nombre": name, "categoria": category, "descripcion": bio}
    if "comando" in install:
        entry["comando"] = install["comando"]
    entry["color"] = color
    if detail is not None:
        entry["detalle"] = detail
    for field_name in ("web", "flathub", "flatpakref", "flatpak"):
        if field_name in install:
            entry[field_name] = install[field_name]
    if dev:
        entry["desarrollador"] = dev
    if order is not None:
        entry["orden"] = order
    if recommended is not None:
        entry["recomendada"] = recommended

    ficha: dict[str, str] = {}
    if sistema is not None:
        ficha["sistema"] = sistema
    if requisitos is not None:
        ficha["requisitos"] = requisitos
    return AppSpec(key=key, entry=entry, ficha=ficha, dev=dev, icon=icon,
                   photos=photos, commands=commands, script_dir=script_dir)


def download_https(url: str, limit: int) -> bytes:
    validate_url(url, "descarga")
    args = ["curl", "--proto", "=https", "--proto-redir", "=https", "--tlsv1.2",
            "-fsSL", "--globoff", "--max-redirs", "5", "--retry", "1",
            "--connect-timeout", "10", "--max-time", "120", "--max-filesize", str(limit), url]
    with tempfile.TemporaryFile() as errors:
        try:
            process = subprocess.Popen(args, stdout=subprocess.PIPE, stderr=errors)
        except FileNotFoundError:
            fail("curl no está instalado")
        try:
            data = bytearray()
            overflow = False
            while True:
                chunk = process.stdout.read(65536)
                if not chunk:
                    break
                data.extend(chunk)
                if len(data) > limit:
                    overflow = True
                    process.kill()
                    break
            if overflow:
                process.wait()
                fail(f"La descarga de {url} supera el límite permitido")
            try:
                code = process.wait(timeout=150)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
                fail(f"No se pudo descargar {url}: tiempo agotado")
            if code:
                errors.seek(0)
                detail = errors.read(65536).decode("utf-8", "replace").strip().splitlines()
                message = detail[-1] if detail else f"código {code}"
                fail(f"No se pudo descargar {url}: {message}")
            return bytes(data)
        finally:
            process.stdout.close()
            if process.poll() is None:
                process.kill()
                process.wait()


class Fetcher:
    def __init__(self, script_dir: Path, offline: bool = False, force: bool = False):
        self.script_dir = script_dir
        self.offline = offline
        self.force = force

    def resolve(self, source: str) -> dict:
        kind = source_kind(source)
        if kind == "github":
            url = github_asset(source, "recurso")
            return {"kind": "url", "url": url, "label": url}
        if kind == "url":
            url = validate_url(source, "recurso")
            return {"kind": "url", "url": url, "label": url}
        path = Path(source)
        if not path.is_absolute():
            path = self.script_dir / path
        return {"kind": "local", "path": path, "label": source}

    def read(self, source: str, limit: int, label: str) -> tuple[bytes, str]:
        resolved = self.resolve(source)
        if resolved["kind"] == "local":
            path = resolved["path"]
            if not path.is_file():
                fail(f"{label}: no existe el archivo local {source}")
            try:
                if path.stat().st_size > limit:
                    fail(f"{label}: {source} supera el tamaño permitido")
                data = path.read_bytes()
            except OSError as error:
                fail(f"{label}: no se pudo leer {source}: {error}")
            if len(data) > limit:
                fail(f"{label}: {source} supera el tamaño permitido")
            return data, source
        if self.offline:
            fail(f"{label}: {source} necesita conexión (modo --sin-red)")
        return download_https(resolved["url"], limit), resolved["url"]


def _icon_png(image: Image.Image, label: str) -> bytes:
    if max(image.size) > 2048 or image.width * image.height > 4_000_000:
        fail(f"{label}: ícono demasiado grande ({image.width}×{image.height})")
    rgba = image.convert("RGBA")
    if max(rgba.size) > 256:
        rgba.thumbnail((256, 256), Image.Resampling.LANCZOS)
    output = BytesIO()
    rgba.save(output, format="PNG")
    return output.getvalue()


def _svg_png(raw: bytes, label: str) -> Image.Image:
    try:
        import gi
        gi.require_version("GdkPixbuf", "2.0")
        from gi.repository import GdkPixbuf
        loader = GdkPixbuf.PixbufLoader()
        loader.write(raw)
        loader.close()
        pixbuf = loader.get_pixbuf()
        if not pixbuf:
            fail(f"{label}: SVG vacío")
        width, height = pixbuf.get_width(), pixbuf.get_height()
        if width < 1 or height < 1 or max(width, height) > 4096 or width * height > 16_000_000:
            fail(f"{label}: dimensiones de SVG fuera de rango")
        scale = min(1.0, 1024 / max(width, height))
        if scale < 1:
            pixbuf = pixbuf.scale_simple(max(1, round(width * scale)), max(1, round(height * scale)),
                                         GdkPixbuf.InterpType.BILINEAR)
        if not pixbuf:
            fail(f"{label}: no se pudo escalar el SVG")
        _, png = pixbuf.save_to_bufferv("png", [], [])
        return Image.open(BytesIO(png), formats=["PNG"])
    except FuyiscriptError:
        raise
    except Exception as error:
        fail(f"{label}: no se pudo leer el SVG con GdkPixbuf ({error})")


def normalize_icon(raw: bytes, label: str) -> bytes:
    try:
        with Image.open(BytesIO(raw), formats=["PNG", "JPEG", "WEBP", "GIF"]) as image:
            if max(image.size) > 2048 or image.width * image.height > 4_000_000:
                fail(f"{label}: ícono demasiado grande ({image.width}×{image.height})")
            image.load()
            return _icon_png(image, label)
    except UnidentifiedImageError:
        stripped = raw.lstrip()
        if stripped.startswith((b"<svg", b"<?xml", b"<!--")):
            with _svg_png(raw, label) as image:
                return _icon_png(image, label)
        fail(f"{label}: formato de ícono no compatible (PNG, JPEG, WebP, GIF o SVG)")
    except FuyiscriptError:
        raise
    except (OSError, ValueError, Image.DecompressionBombError) as error:
        fail(f"{label}: ícono inválido ({error})")


def normalize_photo(raw: bytes, label: str) -> bytes:
    try:
        with Image.open(BytesIO(raw), formats=["PNG", "JPEG", "WEBP"]) as image:
            width, height = image.size
            if width < 360 or max(width, height) > 8192 or width * height > 16_000_000:
                fail(f"{label}: captura inválida ({width}×{height})")
            image.load()
            if image.format in ("PNG", "JPEG"):
                return raw
            output = BytesIO()
            image.convert("RGB").save(output, format="JPEG", quality=88)
            return output.getvalue()
    except FuyiscriptError:
        raise
    except (UnidentifiedImageError, OSError, ValueError, Image.DecompressionBombError) as error:
        fail(f"{label}: captura inválida ({error})")


def atomic_write(path: Path, data: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    handle, name = tempfile.mkstemp(prefix=".fuyiscript-", dir=path.parent)
    try:
        with os.fdopen(handle, "wb") as stream:
            stream.write(data)
        os.chmod(name, 0o644)
        os.replace(name, path)
    except BaseException:
        try:
            os.unlink(name)
        except OSError:
            pass
        raise


def _unique_pairs(pairs):
    data = dict(pairs)
    if len(data) != len(pairs):
        raise FuyiscriptError("clave repetida en JSON")
    return data


def load_json_object(path: Path, label: str) -> dict:
    if not path.exists():
        return {}
    try:
        data = json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=_unique_pairs)
    except FuyiscriptError as error:
        fail(f"{label}: no se pudo leer {path} ({error})")
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as error:
        fail(f"{label}: no se pudo leer {path} ({error})")
    if not isinstance(data, dict):
        fail(f"{label}: {path} debe contener un objeto JSON")
    return data


def write_json(path: Path, data: dict) -> None:
    encoded = (json.dumps(data, indent=2, ensure_ascii=False) + "\n").encode("utf-8")
    atomic_write(path, encoded)


def prepare_assets(spec: AppSpec, fetcher: Fetcher, fichas_dir: Path) -> dict:
    icon_png = None
    if spec.icon:
        raw, label = fetcher.read(spec.icon, MAX_ICON, f"{spec.key} [APP_ICON]")
        icon_png = normalize_icon(raw, label)

    photo_files: list[tuple[int, bytes]] = []
    labels: list[str] = []
    for index, source in enumerate(spec.photos):
        raw, label = fetcher.read(source, MAX_PHOTO, f"{spec.key} [APP_PHOTOS] #{index + 1}")
        photo_files.append((index, normalize_photo(raw, label)))
        labels.append(label)

    meta_path = fichas_dir / f"{spec.key}.json"
    existing = meta_path.exists()
    record = load_json_object(meta_path, f"{spec.key} ficha") if existing else {}
    dirty = False
    if spec.photos and record.get("capturas") != labels:
        record["capturas"] = labels
        dirty = True
    for key in ("sistema", "requisitos"):
        if key in spec.ficha and record.get(key) != spec.ficha[key]:
            record[key] = spec.ficha[key]
            dirty = True
    if spec.dev and record.get("autor") != spec.dev:
        record["autor"] = spec.dev
        dirty = True
    return {"icon": icon_png, "photos": photo_files, "record": record, "meta": meta_path,
            "existing": existing, "dirty": dirty}


def commit_assets(spec: AppSpec, prepared: dict, icons_dir: Path, fichas_dir: Path,
                  log: Callable[[str], None]) -> None:
    if prepared["icon"] is not None:
        atomic_write(icons_dir / f"{spec.key}.png", prepared["icon"])
        log(f"{spec.key} · ícono actualizado")
    photos = prepared["photos"]
    if spec.photos:
        fichas_dir.mkdir(parents=True, exist_ok=True)
        for index, data in photos:
            atomic_write(fichas_dir / f"{spec.key}-{index}.img", data)
        stale = re.compile(re.escape(spec.key) + r"-(\d+)\.img$")
        for candidate in fichas_dir.iterdir():
            match = stale.match(candidate.name)
            if match and int(match.group(1)) >= len(photos):
                if candidate.is_dir() and not candidate.is_symlink():
                    shutil.rmtree(candidate)
                else:
                    candidate.unlink()
        log(f"{spec.key} · {len(photos)} capturas actualizadas")
    if prepared["dirty"] or (not prepared["existing"] and prepared["record"]):
        write_json(prepared["meta"], prepared["record"])


def has_git() -> bool:
    return bool(shutil.which("git"))


def git_clone(url: str, ref: str | None, dest: Path) -> None:
    args = ["git", "clone", "--depth", "1", "--no-recurse-submodules"]
    if ref:
        args += ["--branch", ref]
    args += ["--", url, str(dest)]
    env = os.environ.copy()
    env.update({"GIT_TERMINAL_PROMPT": "0", "GIT_ASKPASS": "/bin/true", "LC_ALL": "C",
                "GIT_CONFIG_NOSYSTEM": "1", "GIT_CONFIG_GLOBAL": os.devnull})
    try:
        result = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                text=True, env=env, timeout=180)
    except FileNotFoundError:
        fail("git no está instalado")
    except subprocess.TimeoutExpired:
        fail(f"No se pudo clonar {url}: tiempo agotado")
    if result.returncode:
        detail = result.stderr.strip().splitlines()
        message = detail[-1] if detail else f"código {result.returncode}"
        fail(f"No se pudo clonar {url}: {message}")


def extract_github_archive(data: bytes, dest: Path) -> None:
    if dest.exists() or dest.is_symlink():
        fail(f"{dest} ya existe")
    parent = dest.parent
    parent.mkdir(parents=True, exist_ok=True)
    temp = parent / f".fuyiscript-{uuid.uuid4().hex}"
    temp.mkdir()
    try:
        with tarfile.open(fileobj=BytesIO(data), mode="r:gz") as archive:
            top: str | None = None
            members = total_declared = total_written = 0
            for member in archive:
                members += 1
                if members > MAX_MEMBERS:
                    fail("El archivo de GitHub contiene demasiados elementos")
                if len(member.name) > 4096 or "\\" in member.name or "\x00" in member.name:
                    fail("El archivo de GitHub contiene rutas inválidas")
                path = PurePosixPath(member.name)
                if path.is_absolute() or any(part == ".." for part in path.parts):
                    fail("El archivo de GitHub contiene rutas inválidas")
                if not path.parts:
                    continue
                if top is None:
                    top = path.parts[0]
                elif path.parts[0] != top:
                    fail("El archivo de GitHub contiene varias raíces")
                if len(path.parts) == 1:
                    if not member.isdir():
                        fail("El archivo de GitHub no tiene una carpeta raíz")
                    continue
                target = temp.joinpath(*path.parts[1:])
                if member.isdir():
                    target.mkdir(parents=True, exist_ok=True)
                elif member.isfile():
                    if member.size < 0 or member.size > MAX_EXTRACTED:
                        fail("El archivo de GitHub tiene un tamaño inválido")
                    total_declared += member.size
                    if total_declared > MAX_EXTRACTED:
                        fail("El archivo de GitHub supera el tamaño descomprimido permitido")
                    target.parent.mkdir(parents=True, exist_ok=True)
                    source = archive.extractfile(member)
                    if source is None:
                        fail("No se pudo leer un archivo de GitHub")
                    copied = 0
                    with source, open(target, "wb") as output:
                        while True:
                            chunk = source.read(1024 * 1024)
                            if not chunk:
                                break
                            copied += len(chunk)
                            total_written += len(chunk)
                            if copied > member.size or total_written > MAX_EXTRACTED:
                                fail("El archivo de GitHub supera el tamaño permitido")
                            output.write(chunk)
                    if copied != member.size:
                        fail("El archivo de GitHub está truncado")
                    os.chmod(target, member.mode & 0o777)
                # Enlaces, dispositivos y otros tipos se ignoran deliberadamente.
            if top is None:
                fail("El archivo de GitHub está vacío")
        temp.rename(dest)
    except FuyiscriptError:
        shutil.rmtree(temp, ignore_errors=True)
        raise
    except (tarfile.TarError, OSError, EOFError) as error:
        shutil.rmtree(temp, ignore_errors=True)
        fail(f"No se pudo extraer el archivo de GitHub ({error})")
    except BaseException:
        shutil.rmtree(temp, ignore_errors=True)
        raise


def download_github_archive(repo: str, ref: str | None) -> bytes:
    refs = [ref] if ref else ["HEAD", "main", "master"]
    errors = []
    for candidate in refs:
        url = f"https://codeload.github.com/{repo}/tar.gz/{quote(candidate, safe='/')}"
        try:
            return download_https(url, MAX_ARCHIVE)
        except FuyiscriptError as error:
            errors.append(str(error))
    fail(f"No se pudo descargar {repo} desde GitHub: {'; '.join(errors)}")


def _remove_dest(path: Path) -> None:
    if path.is_symlink() or path.is_file():
        path.unlink()
    elif path.is_dir():
        shutil.rmtree(path)


class Stage:
    """Carpeta temporal en el mismo sistema de archivos para preparar comandos."""

    def __init__(self, parent: Path):
        self.parent = parent
        self.root: Path | None = None
        self.counter = 0
        self.created_parent = not parent.exists()

    def unique(self) -> Path:
        if self.root is None:
            self.parent.mkdir(parents=True, exist_ok=True)
            self.root = Path(tempfile.mkdtemp(prefix=".fuyiscript-", dir=self.parent))
        self.counter += 1
        return self.root / str(self.counter)

    def cleanup(self) -> None:
        if self.root is not None:
            shutil.rmtree(self.root, ignore_errors=True)
            self.root = None
        if self.created_parent:
            try:
                self.parent.rmdir()
            except OSError:
                pass
            self.created_parent = False


class FileTransaction:
    """Reemplaza archivos y carpetas con copias de resguardo para revertir todo."""

    def __init__(self):
        self.undo: list[tuple[Path, Path | None]] = []
        self.backups: list[Path] = []
        self.created_dirs: list[Path] = []

    @staticmethod
    def backup_path(path: Path) -> Path:
        return path.parent / f".fuyiscript-{uuid.uuid4().hex}.bak"

    def ensure_parent(self, path: Path) -> None:
        missing: list[Path] = []
        parent = path.parent
        while not parent.exists() and parent != parent.parent:
            missing.append(parent)
            parent = parent.parent
        for directory in reversed(missing):
            try:
                directory.mkdir()
            except FileExistsError:
                pass
            else:
                self.created_dirs.append(directory)
        if not path.parent.is_dir():
            raise NotADirectoryError(path.parent)

    def install(self, path: Path, staged: Path) -> None:
        self.ensure_parent(path)
        backup = None
        if path.exists() or path.is_symlink():
            backup = self.backup_path(path)
            os.replace(path, backup)
        try:
            os.replace(staged, path)
        except BaseException:
            if backup is not None and not (path.exists() or path.is_symlink()):
                os.replace(backup, path)
            raise
        self.undo.append((path, backup))
        if backup is not None:
            self.backups.append(backup)

    def write(self, path: Path, data: bytes) -> None:
        self.ensure_parent(path)
        handle, name = tempfile.mkstemp(prefix=".fuyiscript-", dir=path.parent)
        staged = Path(name)
        try:
            with os.fdopen(handle, "wb") as stream:
                stream.write(data)
            os.chmod(staged, 0o644)
            self.install(path, staged)
        except BaseException:
            try:
                staged.unlink()
            except OSError:
                pass
            raise

    def remove(self, path: Path) -> None:
        if not (path.exists() or path.is_symlink()):
            return
        backup = self.backup_path(path)
        os.replace(path, backup)
        self.undo.append((path, backup))
        self.backups.append(backup)

    def rollback(self) -> None:
        for path, backup in reversed(self.undo):
            try:
                if path.exists() or path.is_symlink():
                    _remove_dest(path)
                if backup is not None and (backup.exists() or backup.is_symlink()):
                    os.replace(backup, path)
            except OSError:
                pass
        for directory in reversed(self.created_dirs):
            try:
                directory.rmdir()
            except OSError:
                pass
        self.undo.clear()
        self.backups.clear()
        self.created_dirs.clear()

    def commit(self) -> None:
        for backup in self.backups:
            try:
                _remove_dest(backup)
            except OSError:
                pass
        self.undo.clear()
        self.backups.clear()
        self.created_dirs.clear()


def stage_commands(spec: AppSpec, fetcher: Fetcher, fuentes_dir: Path, stage: Stage,
                   messages: list[str]) -> list[tuple[Path, Path, str]]:
    if not spec.commands:
        return []
    app_dir = fuentes_dir / spec.key
    pending: list[tuple[dict, Path]] = []
    for command in spec.commands:
        dest = app_dir / command["dest"]
        if (dest.exists() or dest.is_symlink()) and not fetcher.force:
            messages.append(f"{spec.key} · {command['dest']} ya existe")
            continue
        if fetcher.offline:
            if command["kind"] in ("git", "github"):
                fail(f"{spec.key}: --sin-red impide ejecutar {command['kind']}")
            if command["kind"] == "download" and source_kind(command["source"]) != "local":
                fail(f"{spec.key}: --sin-red impide descargar {command['source']}")
        pending.append((command, dest))
    operations: list[tuple[Path, Path, str]] = []
    for command, dest in pending:
        staged = stage.unique()
        kind = command["kind"]
        if kind == "download":
            data, _ = fetcher.read(command["source"], MAX_ARCHIVE,
                                   f"{spec.key} [COMMANDS] descargar {command['source']}")
            atomic_write(staged, data)
            operations.append((dest, staged, f"{spec.key} · descargado {command['dest']}"))
        elif kind == "git":
            try:
                git_clone(command["url"], command["ref"], staged)
            except BaseException:
                if staged.exists() or staged.is_symlink():
                    _remove_dest(staged)
                raise
            operations.append((dest, staged, f"{spec.key} · clonado {command['dest']}"))
        else:
            try:
                if has_git():
                    try:
                        git_clone(f"https://github.com/{command['repo']}.git", command["ref"], staged)
                    except FuyiscriptError:
                        if staged.exists() or staged.is_symlink():
                            _remove_dest(staged)
                        archive = download_github_archive(command["repo"], command["ref"])
                        extract_github_archive(archive, staged)
                else:
                    archive = download_github_archive(command["repo"], command["ref"])
                    extract_github_archive(archive, staged)
            except FuyiscriptError:
                if staged.exists() or staged.is_symlink():
                    _remove_dest(staged)
                raise
            operations.append((dest, staged, f"{spec.key} · proyecto {command['dest']} listo"))
    return operations


def encode_json(data: dict) -> bytes:
    return (json.dumps(data, indent=2, ensure_ascii=False) + "\n").encode("utf-8")


def commit_assets(spec: AppSpec, prepared: dict, transaction: FileTransaction,
                  icons_dir: Path, fichas_dir: Path, messages: list[str]) -> None:
    if prepared["icon"] is not None:
        transaction.write(icons_dir / f"{spec.key}.png", prepared["icon"])
        messages.append(f"{spec.key} · ícono actualizado")
    photos = prepared["photos"]
    if spec.photos:
        for index, data in photos:
            transaction.write(fichas_dir / f"{spec.key}-{index}.img", data)
        stale = re.compile(re.escape(spec.key) + r"-(\d+)\.img$")
        for candidate in fichas_dir.iterdir():
            match = stale.match(candidate.name)
            if match and int(match.group(1)) >= len(photos):
                transaction.remove(candidate)
        messages.append(f"{spec.key} · {len(photos)} capturas actualizadas")
    if prepared["dirty"] or (not prepared["existing"] and prepared["record"]):
        transaction.write(prepared["meta"], encode_json(prepared["record"]))


def compile_files(files: Iterable[str | Path], *, catalog_path: Path = DEFAULT_CATALOG,
                  icons_dir: Path = DEFAULT_ICONS, fichas_dir: Path = DEFAULT_FICHAS,
                  fuentes_dir: Path = DEFAULT_FUENTES, offline: bool = False,
                  force: bool = False, run_commands: bool = True,
                  modify_catalog: bool = True,
                  log: Callable[[str], None] = print) -> list[AppSpec]:
    specs = [parse_script(path) for path in files]
    if not specs:
        fail("No hay archivos .fyscript para procesar")
    keys = [spec.key for spec in specs]
    if len(keys) != len(set(keys)):
        fail("Hay dos archivos que definen la misma clave de aplicación")
    catalog: dict = {}
    if modify_catalog:
        catalog = load_json_object(catalog_path, "catálogo")
        used = set()
        for key, entry in catalog.items():
            if not isinstance(entry, dict):
                fail(f"catálogo inválido en {key}")
            order = entry.get("orden", 0)
            if type(order) is int and order and key not in keys:
                used.add(order)
        for spec in specs:
            order = spec.entry.get("orden", 0)
            if order:
                if order in used:
                    fail(f"{spec.key}: el orden {order} ya está usado por otra app")
                used.add(order)
    prepared: list[tuple[AppSpec, dict]] = []
    for spec in specs:
        assert spec.script_dir is not None
        fetcher = Fetcher(spec.script_dir, offline=offline, force=force)
        prepared.append((spec, prepare_assets(spec, fetcher, fichas_dir)))

    messages: list[str] = []
    stage = Stage(fuentes_dir)
    try:
        command_operations: list[tuple[Path, Path, str]] = []
        if run_commands:
            for spec in specs:
                assert spec.script_dir is not None
                fetcher = Fetcher(spec.script_dir, offline=offline, force=force)
                command_operations.extend(stage_commands(spec, fetcher, fuentes_dir, stage, messages))
        transaction = FileTransaction()
        try:
            for dest, staged, message in command_operations:
                transaction.install(dest, staged)
                messages.append(message)
            for spec, assets in prepared:
                commit_assets(spec, assets, transaction, icons_dir, fichas_dir, messages)
            if modify_catalog:
                for spec in specs:
                    catalog[spec.key] = spec.entry
                transaction.write(catalog_path, encode_json(catalog))
                for spec in specs:
                    messages.append(f"{spec.key} · catálogo actualizado ({len(spec.entry)} campos)")
            transaction.commit()
        except BaseException:
            transaction.rollback()
            raise
    finally:
        stage.cleanup()
    for message in messages:
        log(message)
    return specs


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="fuyiscript.py",
        description="Fuyiscript experimental para FuyiOS: valida .fyscript, "
                    "agrega apps al catálogo y descarga íconos, capturas y proyectos.")
    sub = parser.add_subparsers(dest="command", required=True)
    validate = sub.add_parser("validar", help="valida los archivos sin escribir ni usar la red")
    validate.add_argument("archivos", nargs="+", help="archivos .fyscript")
    for name, help_text in (("compilar", "valida, descarga recursos y actualiza catalogo.json"),
                            ("descargar", "valida y descarga recursos sin tocar el catálogo")):
        child = sub.add_parser(name, help=help_text)
        child.add_argument("archivos", nargs="+", help="archivos .fyscript")
        child.add_argument("--catalogo", type=Path, default=DEFAULT_CATALOG,
                           help=f"catalogo.json de destino para compilar (por defecto {DEFAULT_CATALOG})")
        child.add_argument("--iconos", type=Path, default=DEFAULT_ICONS,
                           help="carpeta de íconos de Apps Lib")
        child.add_argument("--fichas", type=Path, default=DEFAULT_FICHAS,
                           help="carpeta de fichas y capturas")
        child.add_argument("--fuentes", type=Path, default=DEFAULT_FUENTES,
                           help="carpeta para [COMMANDS] (se separa por app)")
        child.add_argument("--sin-red", action="store_true",
                           help="rechaza descargas y clones; solo permite recursos locales")
        child.add_argument("--forzar", action="store_true",
                           help="vuelve a descargar o clonar destinos existentes")
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        if args.command == "validar":
            specs = [parse_script(path) for path in args.archivos]
            keys = [spec.key for spec in specs]
            if len(keys) != len(set(keys)):
                fail("Hay dos archivos que definen la misma clave de aplicación")
            for spec in specs:
                print(f"{spec.key} · {spec.entry['nombre']} · válido")
            return 0
        modify = args.command == "compilar"
        specs = compile_files(
            args.archivos, catalog_path=args.catalogo, icons_dir=args.iconos,
            fichas_dir=args.fichas, fuentes_dir=args.fuentes, offline=args.sin_red,
            force=args.forzar, run_commands=True, modify_catalog=modify)
        if not modify:
            for spec in specs:
                print(f"{spec.key} · descarga terminada (catálogo sin cambios)")
        return 0
    except (FuyiscriptError, OSError, ValueError) as error:
        print(f"Fuyiscript: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
