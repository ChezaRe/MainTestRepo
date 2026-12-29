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

ALLOC_CPP = find_file("AllocateTrainingState.cpp")
raw = ALLOC_CPP.read_bytes()
eol = "\r\n" if b"\r\n" in raw else "\n"
txt = raw.decode("utf-8").replace("\r\n", "\n")

NEW_INIT = """\tvoid init() override
\t{
\t\tState::init();
\t\t_txtClass->setColor(213);

\t\tbool allMaxed = true;
\t\tfor (int i = 0; i < 8; ++i)
\t\t{
\t\t\tif (!_isMaxed[i])
\t\t\t{
\t\t\t\tallMaxed = false;
\t\t\t\tbreak;
\t\t\t}
\t\t}

\t\tfor (int i = 0; i < 8; ++i)
\t\t{
\t\t\tconst Uint8 col = allMaxed ? 246 : (_isMaxed[i] ? 241 : 213);
\t\t\t_txtStatNames[i]->setColor(col);
\t\t\t_txtStatValues[i]->setColor(col);
\t\t}
\t}"""

old_init = re.search(
    r"\tvoid init\(\) override\s*\{.*?\n\t\}",
    txt,
    flags=re.S,
)

if old_init:
    txt = txt[:old_init.start()] + NEW_INIT + txt[old_init.end():]
    ALLOC_CPP.write_bytes(txt.replace("\n", eol).encode("utf-8"))
    print("[PATCHED]", ALLOC_CPP)
else:
    print("[WARN] Метод init() в TrainingStatCapsState не найден.")
