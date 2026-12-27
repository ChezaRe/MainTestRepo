filepath = "src/Battlescape/Map.cpp"
with open(filepath, "r", encoding="utf-8") as f:
    content = f.read()

old = "if (!invItem->getUnit() && !invItem->getOwner() && !invItem->getRules()->isFixed() && invItem->getRules()->getBattleType() != BT_CORPSE && invItem->getRules()->getFloorSprite() >= 0)"
new = "if (!invItem->getUnit() && !invItem->getOwner() && !invItem->getRules()->isFixed() && invItem->getRules()->isRecoverable() && invItem->getRules()->getBattleType() != BT_CORPSE && invItem->getRules()->getFloorSprite() > 0 && invItem->getRules()->getInventoryWidth() > 0 && invItem->getRules()->getInventoryHeight() > 0)"

if old not in content:
    raise RuntimeError(f"Pattern not found in {filepath}")

content = content.replace(old, new, 1)
with open(filepath, "w", encoding="utf-8") as f:
    f.write(content)
print("Updated loot item filter with isRecoverable() and floorSprite > 0")
