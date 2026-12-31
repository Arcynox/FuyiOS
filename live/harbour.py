"""Reservas de Harbour. Los SVG del diseñador se instalan después."""
import shutil


def render(folder):
    folder.mkdir(exist_ok=True)
    blank = folder.parent / "blank.svg"
    for name in ("apps", "files", "web", "edit", "notes", "store", "fuyi",
                 "wall", "settings", "trash", "term"):
        shutil.copyfile(blank, folder / f"{name}.svg")
    # La ilustración original, si existe, se instala encima de esta reserva.
    (folder / "edit.svg").write_text("""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64">
<rect x="2" y="2" width="60" height="60" rx="15" fill="#f8fbff"/>
<path d="M13 17h32M13 26h24M13 35h16M13 44h10" stroke="#7293bc" stroke-width="3" stroke-linecap="round"/>
<g transform="translate(48 12) rotate(36)">
<rect width="10" height="38" rx="2" fill="#ed9221"/><path d="M3 6v32" stroke="#ffd676" stroke-width="4"/>
<path d="M0 38h10L5 48Z" fill="#28354a"/><path d="M0 6h10" stroke="#485672" stroke-width="3"/>
</g></svg>""")
