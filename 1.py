import re
from pathlib import Path

def find_file(name: str) -> Path:
    for base in [Path.cwd(), Path(__file__).resolve().parent, Path(r"C:\MainTestRepo"), Path.home() / "Desktop"]:
        if not base.exists():
            continue
        for p in base.rglob("*"):
            if p.is_file() and p.name.lower() == name.lower():
                return p
    raise FileNotFoundError(f"Файл {name} не найден")

def ed(p: Path, fn):
    raw = p.read_bytes()
    eol = "\r\n" if b"\r\n" in raw else "\n"
    t = raw.decode("utf-8").replace("\r\n", "\n")
    nt = fn(t)
    if nt != t:
        p.write_bytes(nt.replace("\n", eol).encode("utf-8"))
        print("[OK]", p)

ALL_H = find_file("SoldierAllStatCapsState.h")
ALLOC_C = find_file("AllocateTrainingState.cpp")
ROOT = ALLOC_C.parents[2]

# 1. Добавляем statCapsColors в allocateMartial обоих interfaces.rul (xcom1 и xcom2)
for rul in ROOT.rglob("interfaces.rul"):
    raw = rul.read_bytes()
    t = raw.decode("utf-8", "ignore").replace("\r\n", "\n")
    if "type: allocateMartial" in t and "id: statCapsColors" not in t:
        eol = "\r\n" if b"\r\n" in raw else "\n"
        is_tftd = "PAL_GEOSCAPE" in t.split("type: allocateMartial")[1][:220]
        block = (
            "      - id: statCapsColors\n"
            + ("        color: 239   # not maxed (yellow)\n        color2: 8    # maxed (red)\n        border: 244  # all maxed\n"
               if is_tftd else
               "        color: 213   # not maxed (yellow)\n        color2: 241  # maxed (red)\n        border: 246  # all maxed (purple)\n")
        )
        t = re.sub(
            r"(  - type: allocateMartial\n(?:    [^\n]+\n)+?      - id: soldierClass\n        color: \d+[^\n]*\n)",
            rf"\1{block}",
            t,
            count=1,
        )
        rul.write_bytes(t.replace("\n", eol).encode("utf-8"))
        print("[OK]", rul.relative_to(ROOT))

# 2. Обновляем SoldierAllStatCapsState.h
def patch_all_h(t: str) -> str:
    old = (
        '\t\tfor (size_t i = 0; i < _n.size(); ++i) { Uint8 c = all ? 246 : (_m[i] ? 241 : 213); _n[i]->setColor(c); _v[i]->setColor(c); }'
    )
    new = (
        '\t\tconst Element *elCols = _game->getMod()->getInterface("allocateMartial")->getElementOptional("statCapsColors");\n'
        '\t\tUint8 cNorm = elCols ? elCols->color : 213, cMax = elCols ? elCols->color2 : 241, cAll = elCols ? elCols->border : 246;\n'
        '\t\tfor (size_t i = 0; i < _n.size(); ++i) { Uint8 c = all ? cAll : (_m[i] ? cMax : cNorm); _n[i]->setColor(c); _v[i]->setColor(c); }'
    )
    return t.replace(old, new, 1)

ed(ALL_H, patch_all_h)

# 3. Обновляем TrainingStatCapsState в AllocateTrainingState.cpp
def patch_alloc_c(t: str) -> str:
    old = (
        '\t\tfor (int i = 0; i < 8; ++i)\n'
        '\t\t{\n'
        '\t\t\tconst Uint8 col = allMaxed ? 246 : (_isMaxed[i] ? 241 : 213);\n'
        '\t\t\t_txtStatNames[i]->setColor(col);\n'
        '\t\t\t_txtStatValues[i]->setColor(col);\n'
        '\t\t}'
    )
    new = (
        '\t\tconst Element *elCols = _game->getMod()->getInterface("allocateMartial")->getElementOptional("statCapsColors");\n'
        '\t\tconst Uint8 cNorm = elCols ? elCols->color : 213;\n'
        '\t\tconst Uint8 cMax = elCols ? elCols->color2 : 241;\n'
        '\t\tconst Uint8 cAll = elCols ? elCols->border : 246;\n'
        '\t\tfor (int i = 0; i < 8; ++i)\n'
        '\t\t{\n'
        '\t\t\tconst Uint8 col = allMaxed ? cAll : (_isMaxed[i] ? cMax : cNorm);\n'
        '\t\t\t_txtStatNames[i]->setColor(col);\n'
        '\t\t\t_txtStatValues[i]->setColor(col);\n'
        '\t\t}'
    )
    return t.replace(old, new, 1)

ed(ALLOC_C, patch_alloc_c)
