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

OLD_UI = re.search(
    r"_window = new Window\(this,[^;]+;\s*"
    r"_txtTitle = new Text\([^;]+;\s*"
    r"_txtStat = new Text\([^;]+;\s*"
    r"_txtProgress = new Text\([^;]+;\s*"
    r"_lstStats = new TextList\([^;]+;\s*"
    r"_btnOk = new TextButton\([^;]+;",
    txt,
    flags=re.S,
)

NEW_UI = """_window = new Window(this, 224, 152, 48, 24, POPUP_BOTH);
\t\t_txtTitle = new Text(208, 17, 56, 32);
\t\t_txtStat = new Text(130, 9, 60, 52);
\t\t_txtProgress = new Text(64, 9, 180, 52);
\t\t_lstStats = new TextList(204, 72, 60, 64);
\t\t_btnOk = new TextButton(120, 16, 100, 152);"""

if OLD_UI:
    txt = txt[:OLD_UI.start()] + NEW_UI + txt[OLD_UI.end():]

txt = re.sub(
    r"_txtProgress->setAlign\([^;]+;\s*"
    r"_txtProgress->setText\([^;]+;\s*"
    r"_lstStats->setColumns\([^;]+;\s*"
    r"_lstStats->setAlign\([^;]+;\s*"
    r"_lstStats->setBackground\([^;]+;\s*"
    r"_lstStats->setMargin\([^;]+;",
    """_txtProgress->setAlign(ALIGN_RIGHT);
\t\t_txtProgress->setText(tr("STR_TRAINING_CAPS_HEADER"));

\t\t_lstStats->setColumns(2, 130, 54);
\t\t_lstStats->setAlign(ALIGN_RIGHT, 1);
\t\t_lstStats->setBackground(_window);
\t\t_lstStats->setMargin(2);""",
    txt,
    count=1,
    flags=re.S,
)

ALLOC_CPP.write_bytes(txt.replace("\n", eol).encode("utf-8"))
print("[PATCHED]", ALLOC_CPP)
