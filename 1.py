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

SOL_CPP = find_file("SoldiersState.cpp")
raw = SOL_CPP.read_bytes()
eol = "\r\n" if b"\r\n" in raw else "\n"
txt = raw.decode("utf-8").replace("\r\n", "\n")

txt = re.sub(
    r"_btnShowClass = new ToggleTextButton\(18, 16, \d+, \d+\);",
    "_btnShowClass = new ToggleTextButton(18, 16, 179, 8);",
    txt,
    count=1,
)

SOL_CPP.write_bytes(txt.replace("\n", eol).encode("utf-8"))
print("[PATCHED]", SOL_CPP)
