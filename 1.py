def p(f, a, b):
    s = open(f, encoding="utf-8").read()
    assert a in s, f + " not found"
    open(f, "w", encoding="utf-8").write(s.replace(a, b, 1))

old_code = """\t\t\t\telse if (test == V_UNIT)
\t\t\t\t{
\t\t\t\t\tBattleUnit *hitUnit = _save->getTile(hitPos)->getUnit();"""

new_code = """\t\t\t\telse if (test == V_UNIT)
\t\t\t\t{
\t\t\t\t\tTile *hitTile = _save->getTile(hitPos);
\t\t\t\t\tBattleUnit *hitUnit = hitTile ? hitTile->getOverlappingUnit(_save) : nullptr;"""

p("src/Battlescape/TileEngine.cpp", old_code, new_code)
print("Fixed V_UNIT nullptr crash in TileEngine::isTileInLOS!")
