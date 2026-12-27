def patch(path, pairs):
    with open(path, "r", encoding="utf-8") as f:
        txt = f.read()
    for old, new in pairs:
        if new in txt:
            continue
        if old not in txt:
            raise RuntimeError(f"Not found in {path}:\n{old}")
        txt = txt.replace(old, new, 1)
    with open(path, "w", encoding="utf-8") as f:
        f.write(txt)
    print(f"OK: {path}")

# 1. src/Battlescape/Inventory.h
patch("src/Battlescape/Inventory.h", [
    (
        "class BattleUnit;",
        "class BattleUnit;\nclass Tile;"
    ),
    (
        "int _groundOffset, _animFrame;",
        "int _groundOffset, _animFrame;\n\tTile *_lastGroundTile = nullptr;"
    )
])

# 2. src/Battlescape/Inventory.cpp
patch("src/Battlescape/Inventory.cpp", [
    (
        "void Inventory::setSelectedUnit(BattleUnit *unit, bool resetGroundOffset)\n"
        "{\n"
        "\t_selUnit = unit;\n"
        "\tif (resetGroundOffset)\n"
        "\t{\n"
        "\t\t_groundOffset = 9999;\n"
        "\t\tarrangeGround(1);\n"
        "\t}\n"
        "}",
        "void Inventory::setSelectedUnit(BattleUnit *unit, bool resetGroundOffset)\n"
        "{\n"
        "\t_selUnit = unit;\n"
        "\tTile *currTile = unit ? unit->getTile() : nullptr;\n"
        "\tif (resetGroundOffset && currTile != _lastGroundTile)\n"
        "\t{\n"
        "\t\t_groundOffset = 9999;\n"
        "\t\tarrangeGround(1);\n"
        "\t}\n"
        "\telse\n"
        "\t{\n"
        "\t\tarrangeGround(0);\n"
        "\t}\n"
        "\t_lastGroundTile = currTile;\n"
        "}"
    ),
    (
        "\telse if (alterOffset < 0)\n"
        "\t{\n"
        "\t\t// one step back\n"
        "\t\t_groundOffset -= slotsX;\n"
        "\n"
        "\t\t// if too much, as many steps forward as possible\n"
        "\t\tif (_groundOffset < 0)\n"
        "\t\t{\n"
        "\t\t\twhile (_xMax >= _groundOffset + slotsX)\n"
        "\t\t\t{\n"
        "\t\t\t\t_groundOffset += slotsX;\n"
        "\t\t\t}\n"
        "\t\t}\n"
        "\t}",
        "\telse if (alterOffset < 0)\n"
        "\t{\n"
        "\t\t// one step back\n"
        "\t\t_groundOffset -= slotsX;\n"
        "\n"
        "\t\t// if too much, as many steps forward as possible\n"
        "\t\tif (_groundOffset < 0)\n"
        "\t\t{\n"
        "\t\t\twhile (_xMax >= _groundOffset + slotsX)\n"
        "\t\t\t{\n"
        "\t\t\t\t_groundOffset += slotsX;\n"
        "\t\t\t}\n"
        "\t\t}\n"
        "\t}\n"
        "\telse\n"
        "\t{\n"
        "\t\twhile (_groundOffset > 0 && _groundOffset >= _xMax)\n"
        "\t\t{\n"
        "\t\t\t_groundOffset = std::max(0, _groundOffset - slotsX);\n"
        "\t\t}\n"
        "\t}"
    )
])
