from pathlib import Path

def find_root() -> Path:
    for base in [Path.cwd(), Path(__file__).resolve().parent, Path(r"C:\MainTestRepo"), Path.home() / "Desktop"]:
        if not base.exists():
            continue
        for p in base.rglob("*"):
            if p.is_file() and p.name.lower() == "allocatetrainingstate.cpp":
                return p.parents[2]
    raise FileNotFoundError("Корень репозитория не найден")

ROOT = find_root()

for rul in ROOT.rglob("interfaces.rul"):
    raw = rul.read_bytes()
    eol = "\r\n" if b"\r\n" in raw else "\n"
    txt = raw.decode("utf-8", "ignore").replace("\r\n", "\n")

    marker = "  - type: allocateMartial\n"
    pos = txt.find(marker)
    if pos == -1:
        continue

    # Определяем конец секции allocateMartial (следующий "  - type:")
    next_type = txt.find("\n  - type:", pos + len(marker))
    if next_type == -1:
        next_type = len(txt)

    section = txt[pos:next_type]
    is_tftd = "PAL_GEOSCAPE" in section

    addition = ""
    if "id: soldierClass" not in section:
        col = "239" if is_tftd else "213"
        addition += f"      - id: soldierClass\n        color: {col}   # yellow\n"

    if "id: statCapsColors" not in section:
        if is_tftd:
            addition += (
                "      - id: statCapsColors\n"
                "        color: 239   # not maxed (yellow)\n"
                "        color2: 8    # maxed (red)\n"
                "        border: 244  # all maxed (cyan)\n"
            )
        else:
            addition += (
                "      - id: statCapsColors\n"
                "        color: 213   # not maxed (yellow)\n"
                "        color2: 241  # maxed (red)\n"
                "        border: 246  # all maxed (purple)\n"
            )

    if addition:
        new_section = section.rstrip("\n") + "\n" + addition
        txt = txt[:pos] + new_section + txt[next_type:]
        rul.write_bytes(txt.replace("\n", eol).encode("utf-8"))
        print("[PATCHED]", rul.relative_to(ROOT))
    else:
        print("[UNCHANGED]", rul.relative_to(ROOT))
