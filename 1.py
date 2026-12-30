from pathlib import Path

def ff(n):
    for b in [Path.cwd(), Path(__file__).resolve().parent, Path(r"C:\MainTestRepo"), Path.home() / "Desktop"]:
        if b.exists():
            for p in b.rglob("*"):
                if p.is_file() and p.name.lower() == n.lower(): return p
    raise FileNotFoundError(n)

IC = ff("InventoryState.cpp")
raw = IC.read_bytes()
eol = "\r\n" if b"\r\n" in raw else "\n"
txt = raw.decode("utf-8").replace("\r\n", "\n")

old_pk = """\t\tif (r->getPainKillerRecovery() > 0.0f && u) {
\t\t\tint mg = (int)(std::max(0, u->getBaseStats()->health - u->getHealth()) * r->getPainKillerRecovery());
\t\t\tstd::ostringstream ss; ss << "+" << moraleGain; es.push_back({ tr("STR_MORALE"), ss.str(), cG });
\t\t}"""

old_pk2 = """\t\tif (r->getPainKillerRecovery() > 0.0f && u) {
\t\t\tint mg = (int)(std::max(0, u->getBaseStats()->health - u->getHealth()) * r->getPainKillerRecovery());
\t\t\tstd::ostringstream ss; ss << "+" << mg; es.push_back({ tr("STR_MORALE"), ss.str(), cG });
\t\t}"""

new_pk = """\t\tif ((r->getPainKillerQuantity() > 0 || it->getPainKillerQuantity() > 0) && r->getPainKillerRecovery() > 0.0f && u) {
\t\t\tint mg = (int)(std::max(0, u->getBaseStats()->health - u->getHealth()) * r->getPainKillerRecovery());
\t\t\tif (mg > 0) {
\t\t\t\tstd::ostringstream ss; ss << "+" << mg; es.push_back({ tr("STR_MORALE"), ss.str(), cG });
\t\t\t}
\t\t}"""

if old_pk2 in txt:
    txt = txt.replace(old_pk2, new_pk, 1)
    IC.write_bytes(txt.replace("\n", eol).encode("utf-8"))
    print("[PATCHED]", IC)
elif old_pk in txt:
    txt = txt.replace(old_pk, new_pk, 1)
    IC.write_bytes(txt.replace("\n", eol).encode("utf-8"))
    print("[PATCHED]", IC)
else:
    print("[WARN] Блок painKillerRecovery не найден.")
