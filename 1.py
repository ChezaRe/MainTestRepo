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

old_block = """\tauto addD = [&](const char *id, int cv) {
\t\tif (cv != 0) {
\t\t\tstd::ostringstream ss;
\t\t\tif (cv < 0) ss << "+" << (-cv);
\t\t\telse ss << cv;
\t\t\tes.push_back({ tr(id), ss.str(), cv < 0 ? cG : cB });
\t\t}
\t};
\taddD("STR_HEALTH", c.Health); addD("STR_STAMINA", c.Energy); addD("STR_MORALE", c.Morale); addD("STR_MANA_POOL", c.Mana); addD("STR_STUN_LEVEL", c.Stun);"""

new_block = """\tauto addD = [&](const char *id, int cv, bool isStun = false) {
\t\tif (cv != 0) {
\t\t\tint d = isStun ? cv : -cv;
\t\t\tstd::ostringstream ss;
\t\t\tif (d > 0) ss << "+" << d;
\t\t\telse ss << d;
\t\t\tes.push_back({ tr(id), ss.str(), cv < 0 ? cG : cB });
\t\t}
\t};
\taddD("STR_HEALTH", c.Health); addD("STR_STAMINA", c.Energy); addD("STR_MORALE", c.Morale); addD("STR_MANA_POOL", c.Mana); addD("STR_STUN_LEVEL", c.Stun, true);"""

if old_block in txt:
    txt = txt.replace(old_block, new_block, 1)
    IC.write_bytes(txt.replace("\n", eol).encode("utf-8"))
    print("[PATCHED]", IC)
else:
    print("[WARN] Целевой блок addD не найден.")
