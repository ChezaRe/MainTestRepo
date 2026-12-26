def p(f, a, b):
    s = open(f, encoding="utf-8").read()
    assert a in s, f + " not found"
    open(f, "w", encoding="utf-8").write(s.replace(a, b, 1))

p("src/Battlescape/Inventory.h",
  "BattleItem *_selItem;",
  "BattleItem *_selItem;\n\tbool _blockPaperdoll = false;")

p("src/Battlescape/Inventory.cpp",
  "{useOnSelf();}",
  "{_blockPaperdoll = true; useOnSelf();}")

p("src/Battlescape/Inventory.cpp",
  "bool Inventory::useOnSelf()",
  "bool Inventory::consumePaperdollBlock() { bool b = _blockPaperdoll; _blockPaperdoll = false; return b; }\nbool Inventory::useOnSelf()")

p("src/Battlescape/InventoryState.cpp",
  "void InventoryState::btnArmorClick(Action *action)\n{\n\t// don't accept clicks when moving items",
  "void InventoryState::btnArmorClick(Action *action)\n{\n\tif (_inv->consumePaperdollBlock()) return;\n\t// don't accept clicks when moving items")

print("Fixed!")
