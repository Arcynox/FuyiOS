#!/usr/bin/python3
"""Pruebas de Fuyiscript: sintaxis, validación, recursos, comandos y reversión."""
import sys
sys.dont_write_bytecode = True
sys.path.insert(0, "live")
from contextlib import redirect_stderr, redirect_stdout
from io import BytesIO, StringIO
import json
import os
from pathlib import Path
import shutil
import tarfile
import tempfile
from unittest.mock import patch

from PIL import Image
import catalogo
import fuyiscript as fy


def expect_failure(function, *args, error=ValueError, **kwargs):
    try:
        function(*args, **kwargs)
    except error:
        return
    raise AssertionError(f"Se esperaba un error en {function.__name__}")


def png_bytes(size=(800, 500), color=(20, 120, 220, 255)):
    buffer = BytesIO()
    Image.new("RGBA", size, color).save(buffer, format="PNG")
    return buffer.getvalue()


def webp_bytes(size=(800, 500), color=(220, 120, 20)):
    buffer = BytesIO()
    Image.new("RGB", size, color).save(buffer, format="WEBP")
    return buffer.getvalue()


def minimal(extra="", key="demo"):
    return (f"[APP_NAME] Demo\n[APP_CATEGORY] Utilidades\n[APP_BIO] Bio de prueba.\n"
            f"[APP_COLOR] #123abc\n[INSTALL]\ncomando: {key}\n" + extra)


# --- Validación de URL y de referencias compartidas con catalogo.py ---
valid_urls = [
    "https://example.com/", "https://sub.example.com/path?x=1#y", "https://EXAMPLE.com/a",
    "https://a-b.c0.example.org/ruta/archivo.flatpakref", "https://getartcraft.com/apps/photocraft",
]
invalid_urls = [
    "http://example.com/", "ftp://example.com/", "https://user:pass@example.com/",
    "https://user@example.com/", "https://example.com:8443/", "https:///x",
    "https://example.com", "https://-example.com/x", "https://example..com/x",
    "https://exa_mple.com/x", "https://example.com/a b", "https://example.com/a\tb",
    "https://example.com/a\x01b", "https://example.com/<>", "https://example.com/\\x",
    "//example.com/x", "javascript:alert(1)", f"https://example.com/{'a' * 2050}",
]
for value in valid_urls:
    assert fy.validate_url(value, "url") == value
    assert catalogo.https_url(value), value
for value in invalid_urls:
    expect_failure(fy.validate_url, value, "url")
    assert not catalogo.https_url(value), value
assert catalogo.flatpak_reference("https://example.com/app/app-oci.flatpakref")
for value in ("https://example.com/app/app.flatpakref?x=1",
              "https://example.com/app/app.flatpakref#x",
              "https://example.com/app/app.plain", "http://example.com/app.flatpakref"):
    assert not catalogo.flatpak_reference(value), value
    if value.startswith("https://example.com/app/app.flatpakref"):
        script = f"""[APP_NAME] Demo
[APP_CATEGORY] Utilidades
[APP_BIO] Bio.
[APP_COLOR] #123abc
[INSTALL]
web: https://example.com/app
flatpak: org.example.App
flatpakref: {value}
"""
        expect_failure(fy.parse_text, script, "demo")

# Todos los enlaces del catálogo publicado pasan la validación estricta.
catalog = json.loads((fy.DEFAULT_CATALOG).read_text(encoding="utf-8"))
assert len(catalog) >= 127
for key, app in catalog.items():
    for field in ("web", "flatpakref"):
        if field in app:
            fy.validate_url(app[field], f"{key}.{field}")
            assert catalogo.https_url(app[field])
    if "flatpakref" in app:
        assert catalogo.flatpak_reference(app["flatpakref"])

# --- Parser y alias ---
spec = fy.parse_text(minimal(), "demo")
assert spec.key == "demo" and spec.entry == {
    "nombre": "Demo", "categoria": "Utilidades", "descripcion": "Bio de prueba.",
    "comando": "demo", "color": "123ABC"}
alias = fy.parse_text("""// comentario
# otro comentario
[APP_ID] demo-app
[APP_NAME]
  Demo   con
  líneas
[APP_DESCRIPTION] Bio con alias.
[APP_CATEGORY] Utilidades
[APP_COLOR]
#a1B2c3
[APP_DETAIL] Detalle
multilínea
[APP_DEVELOPER] Equipo de prueba
[APP_REQUIREMENTS] Necesita conexión
[SYSTEM_REQUIREMENTS] Linux amd64
[APP_ORDER] 12
[APP_RECOMMENDED] sí
[INSTALL]
apt: demo-app
[APP_CAPTURES]
primera.png
""", "otro", None, "alias")
assert alias.key == "demo-app"
assert alias.entry == {
    "nombre": "Demo   con líneas", "categoria": "Utilidades", "descripcion": "Bio con alias.",
    "comando": "demo-app", "color": "A1B2C3", "detalle": "Detalle multilínea",
    "desarrollador": "Equipo de prueba", "orden": 12, "recomendada": True}
assert alias.ficha == {"sistema": "Linux amd64", "requisitos": "Necesita conexión"}
assert alias.photos == ["primera.png"] and alias.dev == "Equipo de prueba"
for value, expected in (("true", True), ("yes", True), ("1", True), ("si", True),
                        ("sí", True), ("verdadero", True), ("false", False), ("no", False),
                        ("0", False), ("falso", False)):
    item = fy.parse_text(minimal(f"[APP_RECOMMENDED] {value}\n"), "demo")
    assert item.entry["recomendada"] is expected

for install, fields in [
    ("comando: /usr/bin/demo", {"comando": "/usr/bin/demo"}),
    ("command: demo", {"comando": "demo"}),
    ("apt: demo", {"comando": "demo"}),
    ("paquete: demo", {"comando": "demo"}),
    ("package: demo", {"comando": "demo"}),
    ("web: https://example.com/demo", {"web": "https://example.com/demo"}),
    ("sitio: https://example.com/demo\nflathub: org.example.Demo",
     {"web": "https://example.com/demo", "flathub": "org.example.Demo"}),
    ("web: https://example.com/demo\nflatpak: org.example.Demo\nflatpakref: https://example.com/demo/demo.flatpakref",
     {"web": "https://example.com/demo", "flatpak": "org.example.Demo",
      "flatpakref": "https://example.com/demo/demo.flatpakref"}),
    ("comando: demo\nflathub: org.example.Demo",
     {"comando": "demo", "flathub": "org.example.Demo"}),
]:
    item = fy.parse_text(minimal().split("[INSTALL]")[0] + "[INSTALL]\n" + install + "\n", "demo")
    for field, value in fields.items():
        assert item.entry[field] == value, (install, field)

bad_scripts = {
    "sin bloque": "[APP_NAME] Demo\n[APP_CATEGORY] Utilidades\n[APP_COLOR] #123abc\n[INSTALL]\ncomando: demo\n",
    "sin nombre": "[APP_CATEGORY] Utilidades\n[APP_BIO] Bio\n[APP_COLOR] #123abc\n[INSTALL]\ncomando: demo\n",
    "sin bio": "[APP_NAME] Demo\n[APP_CATEGORY] Utilidades\n[APP_COLOR] #123abc\n[INSTALL]\ncomando: demo\n",
    "sin categoría": "[APP_NAME] Demo\n[APP_BIO] Bio\n[APP_COLOR] #123abc\n[INSTALL]\ncomando: demo\n",
    "sin color": "[APP_NAME] Demo\n[APP_CATEGORY] Utilidades\n[APP_BIO] Bio\n[INSTALL]\ncomando: demo\n",
    "sin instalar": "[APP_NAME] Demo\n[APP_CATEGORY] Utilidades\n[APP_BIO] Bio\n[APP_COLOR] #123abc\n",
    "bloque desconocido": minimal("[APP_OTHER] x\n"),
    "bloque repetido": minimal("[APP_NAME] Otra\n"),
    "alias repetido": minimal("[APP_DESCRIPTION] Otra\n"),
    "antes de bloque": "texto\n" + minimal(),
    "install vacío": minimal().split("[INSTALL]")[0] + "[INSTALL]\n",
    "install sin clave": minimal().split("[INSTALL]")[0] + "[INSTALL]\ncomando demo\n",
    "install clave repetida": minimal().split("[INSTALL]")[0] + "[INSTALL]\ncomando: demo\ncommand: demo\n",
    "install desconocida": minimal().split("[INSTALL]")[0] + "[INSTALL]\nmagic: demo\n",
    "web con apt": minimal().split("[INSTALL]")[0] + "[INSTALL]\nweb: https://example.com/\napt: demo\n",
    "web con comando": minimal().split("[INSTALL]")[0] + "[INSTALL]\nweb: https://example.com/\ncomando: demo\n",
    "flathub sola": minimal().split("[INSTALL]")[0] + "[INSTALL]\nflathub: org.example.Demo\n",
    "flatpak sola": minimal().split("[INSTALL]")[0] + "[INSTALL]\nweb: https://example.com/\nflatpak: org.example.Demo\n",
    "flatpakref sola": minimal().split("[INSTALL]")[0] + "[INSTALL]\nflatpakref: https://example.com/d.flatpakref\n",
    "flatpakref sin web": minimal().split("[INSTALL]")[0] + "[INSTALL]\nflatpak: org.example.Demo\nflatpakref: https://example.com/d.flatpakref\n",
    "flatpakref con flathub": minimal().split("[INSTALL]")[0] + "[INSTALL]\nweb: https://example.com/\nflatpak: org.example.Demo\nflatpakref: https://example.com/d.flatpakref\nflathub: org.example.Otra\n",
    "flatpakref con apt": minimal().split("[INSTALL]")[0] + "[INSTALL]\nweb: https://example.com/\nflatpak: org.example.Demo\nflatpakref: https://example.com/d.flatpakref\napt: demo\n",
    "apt inválido": minimal().split("[INSTALL]")[0] + "[INSTALL]\napt: Demo_App\n",
    "apt distinta clave": minimal().split("[INSTALL]")[0] + "[INSTALL]\napt: otra\n",
    "flathub inválido": minimal().split("[INSTALL]")[0] + "[INSTALL]\ncomando: demo\nflathub: demo\n",
    "flatpak inválido": minimal().split("[INSTALL]")[0] + "[INSTALL]\nweb: https://example.com/\nflatpak: demo\nflatpakref: https://example.com/d.flatpakref\n",
    "web inválida": minimal().split("[INSTALL]")[0] + "[INSTALL]\nweb: http://example.com/\n",
    "flatpakref inválida": minimal().split("[INSTALL]")[0] + "[INSTALL]\nweb: https://example.com/\nflatpak: org.example.Demo\nflatpakref: http://example.com/d.flatpakref\n",
    "comando largo": minimal().split("[INSTALL]")[0] + "[INSTALL]\ncomando: " + "x" * 501 + "\n",
    "color sin hex": minimal().replace("#123abc", "xyz"),
    "color corta": minimal().replace("#123abc", "#123"),
    "color vacía": minimal().replace("#123abc", ""),
    "orden negativo": minimal("[APP_ORDER] -1\n"),
    "orden grande": minimal("[APP_ORDER] 1000000\n"),
    "orden texto": minimal("[APP_ORDER] uno\n"),
    "recomendada inválida": minimal("[APP_RECOMMENDED] quizás\n"),
    "clave mayúscula": minimal() + "[APP_ID] Demo\n",
    "clave inválida": minimal() + "[APP_ID] demo_app\n",
    "icono vacío": minimal("[APP_ICON]\n"),
    "dos iconos": minimal("[APP_ICON] a.png\nb.png\n"),
    "fotos vacías": minimal("[APP_PHOTOS]\n"),
    "muchas fotos": minimal("[APP_PHOTOS]\n" + "\n".join(f"f{i}.png" for i in range(9)) + "\n"),
    "icono http": minimal("[APP_ICON] http://example.com/i.png\n"),
    "foto ftp": minimal("[APP_PHOTOS] ftp://example.com/i.png\n"),
    "control en bio": "[APP_NAME] Demo\n[APP_CATEGORY] Utilidades\n[APP_BIO] Bio\x01\n[APP_COLOR] #123abc\n[INSTALL]\ncomando: demo\n",
    "nombre largo": minimal().replace("[APP_NAME] Demo", "[APP_NAME] " + "x" * 121),
}
# El error de "flatpakref inválida" debe ser por URL, no por una combinación.
for name, text in bad_scripts.items():
    expect_failure(fy.parse_text, text, "demo")
for value in ("https://example.com/a b", "https://user:pass@example.com/a",
              "https://example.com:443/a", "https://-bad.example/a", "https://example.com"):
    expect_failure(fy.validate_url, value, "url")

# Comandos y orígenes GitHub.
assert fy.github_asset("github:Owner/Repo@main/Path/img.png", "x") == (
    "https://raw.githubusercontent.com/Owner/Repo/main/Path/img.png")
assert fy.github_asset("github:Owner/Repo/icon.svg", "x") == (
    "https://raw.githubusercontent.com/Owner/Repo/HEAD/icon.svg")
assert fy.github_asset("github:owner/repo@feature/x/a%20b.png", "x") == (
    "https://raw.githubusercontent.com/owner/repo/feature/x/a%2520b.png")
for bad in ("github:owner/repo@main/../x", "github:owner/repo@main//x", "github:owner/repo",
            "github:../repo@main/x", "github:owner/repo@..bad/x", "github:owner/repo@main/"):
    expect_failure(fy.github_asset, bad, "x")
assert fy.parse_git_source("https://github.com/acme/tool.git#main", "git") == (
    "https://github.com/acme/tool.git", "main", "tool")
assert fy.parse_git_source("github:acme/tool@dev", "git") == (
    "https://github.com/acme/tool.git", "dev", "tool")
assert fy.parse_git_source("github:acme/tool", "git") == (
    "https://github.com/acme/tool.git", None, "tool")
assert fy.parse_git_source("https://example.com/acme/tool/", "git") == (
    "https://example.com/acme/tool/", None, "tool")
for bad in ("git@github.com:acme/tool.git", "http://example.com/acme/tool", "https://example.com/",
            "https://example.com/a.git#uno#dos", "github:acme/tool#main", "https://example.com/a#..bad"):
    expect_failure(fy.parse_git_source, bad, "git")

commands = fy.parse_text(minimal("""[COMMANDS]
descargar guia.bin -> docs/guia.bin
download https://example.com/a.pdf
descargar github:acme/tool@main/README.md -> docs/README.md
clonar https://github.com/acme/tool.git#main -> codigo
git: https://github.com/acme/otro.git -> otro
proyecto acme/tool@main -> proyecto
github: acme/tercero@dev
"""), "demo", None)
assert [cmd["kind"] for cmd in commands.commands] == [
    "download", "download", "download", "git", "git", "github", "github"]
assert commands.commands[0]["dest"] == "docs/guia.bin"
assert commands.commands[1]["dest"] == "a.pdf"
assert commands.commands[2]["source"] == "github:acme/tool@main/README.md"
assert commands.commands[3] == {"kind": "git", "url": "https://github.com/acme/tool.git",
                                "ref": "main", "dest": "codigo"}
assert commands.commands[4]["ref"] is None and commands.commands[4]["dest"] == "otro"
assert commands.commands[5] == {"kind": "github", "repo": "acme/tool", "ref": "main",
                                "dest": "proyecto"}
assert commands.commands[6]["dest"] == "tercero"
for bad in (minimal("[COMMANDS]\ndescargar guia.bin -> ../fuera\n"),
            minimal("[COMMANDS]\ndescargar guia.bin -> /absoluto\n"),
            minimal("[COMMANDS]\ndescargar guia.bin -> docs\\guia.bin\n"),
            minimal("[COMMANDS]\nproyecto acme/tool -> code\nproyecto acme/otro -> code/sub\n"),
            minimal("[COMMANDS]\nproyecto acme/tool@main -> code\nproyecto acme/otro@main -> code\n"),
            minimal("[COMMANDS]\nproyecto acme/tool@main -> a -> b\n"),
            minimal("[COMMANDS]\nproyecto acme/tool@main\nproyecto acme/tool@dev\n"),
            minimal("[COMMANDS]\nborrar acme/tool\n"),
            minimal("[COMMANDS]\nproyecto acme\n"),
            minimal("[COMMANDS]\nclonar http://example.com/a.git\n"),
            minimal("[COMMANDS]\ndescargar https://example.com/a b.pdf\n"),
            minimal("[COMMANDS]\ndescargar https://example.com/a.pdf -> .\n"),
            minimal("[COMMANDS]\nproyecto acme/tool@main -> -code\n")):
    expect_failure(fy.parse_text, bad, "demo", None)

# El parser rechaza extensiones ajenas y archivos locales faltantes.
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    wrong = root / "app.txt"
    wrong.write_text(minimal(), encoding="utf-8")
    expect_failure(fy.parse_script, wrong)
    missing = root / "falta.fyscript"
    missing.write_text(minimal("[APP_ICON] no-existe.png\n"), encoding="utf-8")
    expect_failure(fy.parse_script, missing)
    binary = root / "binario.fyscript"
    binary.write_bytes(b"\xff\xfe")
    expect_failure(fy.parse_script, binary)
    huge = root / "grande.fyscript"
    huge.write_bytes(b"x" * (fy.MAX_SCRIPT + 1))
    expect_failure(fy.parse_script, huge)
    good = root / "bien.fyscript"
    good.write_text(minimal(), encoding="utf-8")
    assert fy.parse_script(good).key == "bien"

# Recursos locales: ícono, SVG, capturas, WebP y ficha existente.
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    project = root / "proyecto"
    project.mkdir()
    icon = Image.new("RGBA", (512, 300), (0, 0, 0, 0))
    icon.paste((12, 34, 56, 255), (100, 50, 300, 250))
    icon.save(project / "icono.png")
    (project / "captura.png").write_bytes(png_bytes())
    (project / "captura.webp").write_bytes(webp_bytes())
    (project / "guia.bin").write_bytes(b"guia")
    (project / "svg.svg").write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64">'
        '<rect x="16" y="16" width="32" height="32" fill="#ff0000"/></svg>', encoding="utf-8")
    script = project / "demo.fyscript"
    script.write_text(minimal("""[APP_PHOTOS]
captura.png
captura.webp
[APP_ICON]
icono.png
[COMMANDS]
descargar guia.bin -> docs/guia.bin
descargar guia.bin -> docs/copia.bin
"""), encoding="utf-8")
    catalog_path = root / "catalogo.json"
    original_catalog = json.dumps({"base": {
        "nombre": "Base", "categoria": "Utilidades", "descripcion": "App base",
        "comando": "base", "color": "112233"}, "demo": {
        "nombre": "Demo vieja", "categoria": "Utilidades", "descripcion": "Vieja",
        "comando": "demo", "color": "000000", "orden": 7}}, indent=2) + "\n"
    catalog_path.write_text(original_catalog, encoding="utf-8")
    icons, fichas, fuentes = root / "iconos", root / "fichas", root / "fuentes"
    fichas.mkdir()
    (fichas / "demo.json").write_text(json.dumps({
        "votos": [1, 2, 3, 4, 5], "odrs": "org.example.Demo.desktop", "capturas": ["vieja.png"],
        "sobrante": "se conserva"}), encoding="utf-8")
    (fichas / "demo-2.img").write_bytes(png_bytes())
    (fichas / "demo-5.img").write_bytes(png_bytes())
    (fichas / "demo-nota.img").write_bytes(b"nota")
    (fichas / "otra-4.img").write_bytes(b"otra")
    (fuentes / "demo" / "docs").mkdir(parents=True)
    (fuentes / "demo" / "docs" / "guia.bin").write_bytes(b"vieja guia")
    messages = []
    specs = fy.compile_files([script], catalog_path=catalog_path, icons_dir=icons,
                             fichas_dir=fichas, fuentes_dir=fuentes, offline=True,
                             log=messages.append)
    assert specs[0].key == "demo"
    with Image.open(icons / "demo.png") as output:
        assert output.mode == "RGBA" and output.size == (256, 150)
        assert output.getchannel("A").getextrema() == (0, 255)
    assert (fichas / "demo-0.img").read_bytes() == (project / "captura.png").read_bytes()
    converted = (fichas / "demo-1.img").read_bytes()
    assert converted.startswith(b"\xff\xd8")
    with Image.open(BytesIO(converted)) as output:
        assert output.format == "JPEG" and output.width >= 360 and output.height >= 225
    assert not (fichas / "demo-2.img").exists() and not (fichas / "demo-5.img").exists()
    assert (fichas / "demo-nota.img").exists() and (fichas / "otra-4.img").exists()
    record = json.loads((fichas / "demo.json").read_text(encoding="utf-8"))
    assert record == {"votos": [1, 2, 3, 4, 5], "odrs": "org.example.Demo.desktop",
                      "capturas": ["captura.png", "captura.webp"], "sobrante": "se conserva"}
    assert (fuentes / "demo/docs/guia.bin").read_bytes() == b"vieja guia"
    assert (fuentes / "demo/docs/copia.bin").read_bytes() == b"guia"
    assert any("ya existe" in message for message in messages)
    merged = json.loads(catalog_path.read_text(encoding="utf-8"))
    assert merged["base"] == json.loads(original_catalog)["base"]
    assert merged["demo"]["nombre"] == "Demo" and "orden" not in merged["demo"]
    # --forzar reemplaza el destino existente y conserva el resto.
    fy.compile_files([script], catalog_path=catalog_path, icons_dir=icons,
                     fichas_dir=fichas, fuentes_dir=fuentes, offline=True, force=True,
                     log=messages.append)
    assert (fuentes / "demo/docs/guia.bin").read_bytes() == b"guia"
    # Un SVG se rasteriza con transparencia.
    svg_script = project / "svgapp.fyscript"
    svg_script.write_text(minimal().replace("comando: demo", "comando: svgapp") +
                          "[APP_ICON] svg.svg\n", encoding="utf-8")
    fy.compile_files([svg_script], catalog_path=None, icons_dir=icons, fichas_dir=fichas,
                     fuentes_dir=fuentes, offline=True, modify_catalog=False, log=lambda _: None)
    with Image.open(icons / "svgapp.png") as output:
        assert output.mode == "RGBA" and output.size == (64, 64)
        assert output.getchannel("A").getextrema() == (0, 255)

# Órdenes duplicadas, claves repetidas y modo sin conexión no escriben nada.
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    project = root / "proyecto"
    project.mkdir()
    (project / "guia.bin").write_bytes(b"local")
    script = project / "demo.fyscript"
    script.write_text(minimal(), encoding="utf-8")
    catalog_path = root / "catalogo.json"
    base_catalog = json.dumps({"otra": {
        "nombre": "Otra", "categoria": "Utilidades", "descripcion": "Otra",
        "comando": "otra", "color": "112233", "orden": 9}}, indent=2) + "\n"
    catalog_path.write_text(base_catalog, encoding="utf-8")
    conflict = project / "conflicto.fyscript"
    conflict.write_text(minimal("[APP_ORDER] 9\n"), encoding="utf-8")
    icons, fichas, fuentes = root / "iconos", root / "fichas", root / "fuentes"
    expect_failure(fy.compile_files, [script, conflict], catalog_path=catalog_path,
                   icons_dir=icons, fichas_dir=fichas, fuentes_dir=fuentes, offline=True,
                   log=lambda _: None)
    assert catalog_path.read_text(encoding="utf-8") == base_catalog
    assert not icons.exists() and not fichas.exists() and not fuentes.exists()
    copy = project / "copia.fyscript"
    copy.write_text(minimal().replace("[APP_NAME] Demo", "[APP_ID] demo\n[APP_NAME] Demo"),
                    encoding="utf-8")
    expect_failure(fy.compile_files, [script, copy], catalog_path=catalog_path,
                   icons_dir=icons, fichas_dir=fichas, fuentes_dir=fuentes, offline=True,
                   log=lambda _: None)
    assert catalog_path.read_text(encoding="utf-8") == base_catalog

    remote = project / "remota.fyscript"
    remote.write_text(minimal("[APP_ICON] https://example.com/i.png\n[COMMANDS]\n"
                              "descargar https://example.com/g.bin -> g.bin\n"), encoding="utf-8")
    expect_failure(fy.compile_files, [remote], catalog_path=catalog_path, icons_dir=icons,
                   fichas_dir=fichas, fuentes_dir=fuentes, offline=True)
    assert catalog_path.read_text(encoding="utf-8") == base_catalog
    assert not icons.exists() and not fichas.exists() and not fuentes.exists()
    remote2 = project / "remota2.fyscript"
    remote2.write_text(minimal("[COMMANDS]\ndescargar https://example.com/g.bin -> g.bin\n"),
                       encoding="utf-8")
    expect_failure(fy.compile_files, [remote2], catalog_path=catalog_path, icons_dir=icons,
                   fichas_dir=fichas, fuentes_dir=fuentes, offline=True)
    assert not (fuentes / "remota2").exists() and not (fuentes / "demo").exists()
    git_script = project / "gitapp.fyscript"
    git_script.write_text(minimal("[COMMANDS]\nproyecto acme/tool@main -> code\n"), encoding="utf-8")
    expect_failure(fy.compile_files, [git_script], catalog_path=catalog_path, icons_dir=icons,
                   fichas_dir=fichas, fuentes_dir=fuentes, offline=True)
    assert not fuentes.exists()

    # Descargar no toca el catálogo, pero sí escribe recursos y comandos.
    local_script = project / "local.fyscript"
    local_script.write_text(minimal("[APP_PHOTOS]\ncaptura.png\n[COMMANDS]\n"
                                    "descargar guia.bin -> docs/guia.bin\n"), encoding="utf-8")
    (project / "captura.png").write_bytes(png_bytes())
    fy.compile_files([local_script], catalog_path=catalog_path, icons_dir=icons,
                     fichas_dir=fichas, fuentes_dir=fuentes, offline=True,
                     modify_catalog=False, log=lambda _: None)
    assert catalog_path.read_text(encoding="utf-8") == base_catalog
    assert (fuentes / "local/docs/guia.bin").read_bytes() == b"local"
    assert (fichas / "local-0.img").exists()
    record = json.loads((fichas / "local.json").read_text(encoding="utf-8"))
    assert record["capturas"] == ["captura.png"]

# Simulación de red: descarga HTTPS, git, GitHub y archivo comprimido de respaldo.
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    project = root / "proyecto"
    project.mkdir()
    downloaded = []

    def fake_download(url, limit):
        downloaded.append((url, limit))
        return b"descargado"

    archive_buffer = BytesIO()
    with tarfile.open(fileobj=archive_buffer, mode="w:gz") as archive:
        root_dir = tarfile.TarInfo("repo-main/")
        root_dir.type = tarfile.DIRTYPE
        root_dir.mode = 0o755
        archive.addfile(root_dir)
        content = b"contenido"
        member = tarfile.TarInfo("repo-main/archivo.txt")
        member.size = len(content)
        member.mode = 0o644
        archive.addfile(member, BytesIO(content))
    archive_bytes = archive_buffer.getvalue()

    def fake_archive(repo, ref):
        return archive_bytes

    script = project / "red.fyscript"
    script.write_text(minimal("""[COMMANDS]
descargar https://example.com/dato.bin -> data/dato.bin
clonar https://github.com/acme/tool.git#main -> clon
proyecto acme/repo@main -> proyecto
descargar github:acme/repo@main/README.md -> docs/README.md
"""), encoding="utf-8")

    def fake_git(url, ref, dest):
        if "repo.git" in url and ref == "main":
            raise fy.FuyiscriptError("fallo git simulado")
        dest.mkdir(parents=True)
        (dest / "git.txt").write_text(f"{url}|{ref}", encoding="utf-8")

    with patch.object(fy, "download_https", side_effect=fake_download), \
            patch.object(fy, "download_github_archive", side_effect=fake_archive), \
            patch.object(fy, "has_git", return_value=True), \
            patch.object(fy, "git_clone", side_effect=fake_git):
        fy.compile_files([script], catalog_path=None, icons_dir=root / "iconos",
                         fichas_dir=root / "fichas", fuentes_dir=root / "fuentes",
                         modify_catalog=False, log=lambda _: None)
    assert (root / "fuentes/red/data/dato.bin").read_bytes() == b"descargado"
    assert (root / "fuentes/red/clon/git.txt").read_text() == (
        "https://github.com/acme/tool.git|main")
    # El clon de GitHub falla y se usa el archivo comprimido.
    assert (root / "fuentes/red/proyecto/archivo.txt").read_bytes() == b"contenido"
    assert (root / "fuentes/red/docs/README.md").read_bytes() == b"descargado"
    assert {url for url, _ in downloaded} == {
        "https://example.com/dato.bin",
        "https://raw.githubusercontent.com/acme/repo/main/README.md"}
    # Sin Git se usa directamente el archivo comprimido.
    other = project / "singit.fyscript"
    other.write_text(minimal().replace("comando: demo", "comando: singit") +
                     "[COMMANDS]\nproyecto acme/repo@main -> code\n", encoding="utf-8")
    with patch.object(fy, "download_github_archive", side_effect=fake_archive), \
            patch.object(fy, "has_git", return_value=False):
        fy.compile_files([other], catalog_path=None, icons_dir=root / "iconos",
                         fichas_dir=root / "fichas", fuentes_dir=root / "fuentes",
                         modify_catalog=False, log=lambda _: None)
    assert (root / "fuentes/singit/code/archivo.txt").read_bytes() == b"contenido"

# Extracción segura de archivos de GitHub.
def make_archive(entries):
    buffer = BytesIO()
    with tarfile.open(fileobj=buffer, mode="w:gz") as archive:
        for name, kind, data, mode in entries:
            info = tarfile.TarInfo(name)
            info.mode = mode
            if kind == "dir":
                info.type = tarfile.DIRTYPE
                archive.addfile(info)
            elif kind == "symlink":
                info.type = tarfile.SYMTYPE
                info.linkname = "../fuera"
                archive.addfile(info)
            elif kind == "fifo":
                info.type = tarfile.FIFOTYPE
                archive.addfile(info)
            else:
                info.size = len(data)
                archive.addfile(info, BytesIO(data))
    return buffer.getvalue()


with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    target = root / "extraido"
    archive = make_archive([
        ("repo-main/", "dir", b"", 0o755),
        ("repo-main/run.sh", "file", b"eco", 0o755),
        ("repo-main/sub/data.txt", "file", b"datos", 0o644),
        ("repo-main/enlace", "symlink", b"", 0o777),
        ("repo-main/tubo", "fifo", b"", 0o644),
    ])
    fy.extract_github_archive(archive, target)
    assert (target / "run.sh").read_bytes() == b"eco"
    assert os.stat(target / "run.sh").st_mode & 0o111
    assert (target / "sub/data.txt").read_bytes() == b"datos"
    assert not (target / "enlace").exists() and not (target / "enlace").is_symlink()
    assert not (target / "tubo").exists()
    assert not [p for p in root.iterdir() if p.name.startswith(".fuyiscript-")]
    expect_failure(fy.extract_github_archive, archive, target)

    for entries, limit_name, limit in [
        ([("repo-main/../x", "file", b"x", 0o644)], None, None),
        ([("../x", "file", b"x", 0o644)], None, None),
        ([("/abs/x", "file", b"x", 0o644)], None, None),
        ([("repo-main\\x", "file", b"x", 0o644)], None, None),
        ([("a/x", "file", b"x", 0o644), ("b/y", "file", b"y", 0o644)], None, None),
        ([("archivo", "file", b"x", 0o644)], None, None),
        ([], None, None),
        ([("repo-main/", "dir", b"", 0o755), ("repo-main/a", "file", b"123456", 0o644)],
         "MAX_EXTRACTED", 5),
        ([("repo-main/", "dir", b"", 0o755), ("repo-main/a", "file", b"123", 0o644),
          ("repo-main/b", "file", b"456", 0o644)], "MAX_EXTRACTED", 5),
        ([("repo-main/", "dir", b"", 0o755), ("repo-main/a", "file", b"1", 0o644),
          ("repo-main/b", "file", b"2", 0o644)], "MAX_MEMBERS", 1),
    ]:
        data = make_archive(entries)
        dest = root / "malo"
        if limit_name:
            with patch.object(fy, limit_name, limit):
                expect_failure(fy.extract_github_archive, data, dest)
        else:
            expect_failure(fy.extract_github_archive, data, dest)
        assert not dest.exists()
        assert not [p for p in root.iterdir() if p.name.startswith(".fuyiscript-")]
    expect_failure(fy.extract_github_archive, b"no es gzip", root / "roto")
    assert not (root / "roto").exists()

# Reversión completa si falla la escritura de la segunda app.
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    project = root / "proyecto"
    project.mkdir()
    (project / "captura.png").write_bytes(png_bytes())
    for key in ("primera", "segunda"):
        (project / f"{key}.png").write_bytes(png_bytes((64, 64)))
        (project / f"{key}.bin").write_bytes(key.encode())
        (project / f"{key}.fyscript").write_text(
            minimal(f"[APP_ICON]\n{key}.png\n[APP_PHOTOS]\ncaptura.png\n"
                    f"[COMMANDS]\ndescargar {key}.bin -> docs/{key}.bin\n").replace(
                        "comando: demo", f"comando: {key}"), encoding="utf-8")
    catalog_path = root / "catalogo.json"
    original_catalog = json.dumps({"base": {
        "nombre": "Base", "categoria": "Utilidades", "descripcion": "Base",
        "comando": "base", "color": "112233"}}, indent=2) + "\n"
    catalog_path.write_text(original_catalog, encoding="utf-8")
    icons, fichas, fuentes = root / "iconos", root / "fichas", root / "fuentes"
    icons.mkdir()
    fichas.mkdir()
    (icons / "primera.png").write_bytes(b"viejo icono")
    (fichas / "primera.json").write_text('{"capturas":["vieja"],"nota":"conservar"}\n',
                                         encoding="utf-8")
    (fichas / "primera-0.img").write_bytes(b"vieja captura")
    (fuentes / "primera/docs").mkdir(parents=True)
    (fuentes / "primera/docs/primera.bin").write_bytes(b"viejo comando")
    original_commit = fy.commit_assets
    calls = []

    def failing_commit(*args, **kwargs):
        calls.append(args[0].key)
        if len(calls) == 2:
            raise OSError("fallo simulado al escribir")
        return original_commit(*args, **kwargs)

    with patch.object(fy, "commit_assets", side_effect=failing_commit):
        expect_failure(fy.compile_files, [project / "primera.fyscript", project / "segunda.fyscript"],
                       catalog_path=catalog_path, icons_dir=icons, fichas_dir=fichas,
                       fuentes_dir=fuentes, offline=True, force=True, log=lambda _: None,
                       error=OSError)
    assert calls == ["primera", "segunda"]
    assert catalog_path.read_text(encoding="utf-8") == original_catalog
    assert (icons / "primera.png").read_bytes() == b"viejo icono"
    assert not (icons / "segunda.png").exists()
    assert json.loads((fichas / "primera.json").read_text(encoding="utf-8")) == {
        "capturas": ["vieja"], "nota": "conservar"}
    assert (fichas / "primera-0.img").read_bytes() == b"vieja captura"
    assert not (fichas / "segunda.json").exists() and not (fichas / "segunda-0.img").exists()
    assert (fuentes / "primera/docs/primera.bin").read_bytes() == b"viejo comando"
    assert not (fuentes / "segunda").exists()
    assert not [p for p in root.rglob(".fuyiscript-*")]
    assert not [p for p in icons.iterdir() if p.name.startswith(".fuyiscript-")]
    assert not [p for p in fichas.iterdir() if p.name.startswith(".fuyiscript-")]

# JSON repetido y comandos locales con límites.
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    duplicate = root / "dup.json"
    duplicate.write_text('{"a": 1, "a": 2}\n', encoding="utf-8")
    expect_failure(fy.load_json_object, duplicate, "catálogo")
    project = root / "proyecto"
    project.mkdir()
    (project / "x.bin").write_bytes(b"12345")
    script = project / "limits.fyscript"
    script.write_text(minimal("[COMMANDS]\ndescargar x.bin -> y.bin\n"), encoding="utf-8")
    with patch.object(fy, "MAX_ARCHIVE", 4):
        expect_failure(fy.compile_files, [script], catalog_path=None, icons_dir=root / "i",
                       fichas_dir=root / "f", fuentes_dir=root / "u",
                       modify_catalog=False, offline=True, log=lambda _: None)
    assert not (root / "u").exists()

# Ejemplos y CLI.
examples = Path("ejemplos/fuyiscript")
pinta = fy.parse_script(examples / "pinta.fyscript")
assert pinta.key == "pinta" and pinta.entry["flathub"] == "com.github.PintaProject.Pinta"
assert pinta.entry["comando"] == "pinta" and pinta.entry["categoria"] == "Editores de fotos"
template = fy.parse_script(examples / "plantilla-artcraft.fyscript")
assert template.key == "mi-app" and template.entry["categoria"] == "ArtCraft"
assert template.entry["flatpak"] == "org.ejemplo.MiApp"
assert template.entry["flatpakref"].endswith(".flatpakref")
assert [cmd["kind"] for cmd in template.commands] == ["github", "download", "download"]
assert template.commands[1]["source"] == "github:Arcynox/FuyiOS@main/README.md"

for args, expected in [
    (["validar", str(examples / "pinta.fyscript"),
      str(examples / "plantilla-artcraft.fyscript")], "mi-app · Mi App · válido"),
    (["validar", str(examples / "pinta.fyscript")], "pinta · Pinta · válido"),
]:
    out, err = StringIO(), StringIO()
    with redirect_stdout(out), redirect_stderr(err):
        assert fy.main(args) == 0
    assert expected in out.getvalue() and not err.getvalue()

out, err = StringIO(), StringIO()
with redirect_stdout(out), redirect_stderr(err):
    assert fy.main(["validar", str(examples / "no-existe.fyscript")]) == 1
assert "Fuyiscript:" in err.getvalue()

with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    catalog_path = root / "catalogo.json"
    catalog_path.write_text("{}\n", encoding="utf-8")
    icons, fichas, fuentes = root / "iconos", root / "fichas", root / "fuentes"
    out, err = StringIO(), StringIO()
    with redirect_stdout(out), redirect_stderr(err):
        assert fy.main(["compilar", str(examples / "pinta.fyscript"), "--sin-red",
                        "--catalogo", str(catalog_path), "--iconos", str(icons),
                        "--fichas", str(fichas), "--fuentes", str(fuentes)]) == 0
    compiled = json.loads(catalog_path.read_text(encoding="utf-8"))
    assert compiled["pinta"]["nombre"] == "Pinta"
    assert "flathub" in compiled["pinta"] and "comando" in compiled["pinta"]
    assert not err.getvalue()
    # descargar con recursos locales no modifica el catálogo.
    project = root / "local"
    project.mkdir()
    (project / "icono.png").write_bytes(png_bytes((64, 64)))
    (project / "captura.png").write_bytes(png_bytes())
    (project / "dato.txt").write_text("dato", encoding="utf-8")
    local = project / "localapp.fyscript"
    local.write_text(minimal("[APP_ICON] icono.png\n[APP_PHOTOS] captura.png\n"
                             "[COMMANDS] descargar dato.txt -> docs/dato.txt\n"
                             ).replace("comando: demo", "comando: localapp"), encoding="utf-8")
    before = catalog_path.read_text(encoding="utf-8")
    out, err = StringIO(), StringIO()
    with redirect_stdout(out), redirect_stderr(err):
        assert fy.main(["descargar", str(local), "--sin-red", "--catalogo", str(catalog_path),
                        "--iconos", str(icons), "--fichas", str(fichas),
                        "--fuentes", str(fuentes)]) == 0
    assert catalog_path.read_text(encoding="utf-8") == before
    assert (icons / "localapp.png").exists() and (fichas / "localapp-0.img").exists()
    assert (fuentes / "localapp/docs/dato.txt").read_text(encoding="utf-8") == "dato"
    assert "catálogo sin cambios" in out.getvalue()

print("Fuyiscript OK")
