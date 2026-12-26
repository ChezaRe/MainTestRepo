def p(f, a, b):
    s = open(f, encoding="utf-8").read()
    assert a in s, f + " not found"
    open(f, "w", encoding="utf-8").write(s.replace(a, b, 1))

old_cost = """\tint mc = 0;
\tif (!_selfUsedInHand && _selItem->getSlot() && _selItem->getSlot()->getType() != INV_HAND) {
\t\tint cR = _inventorySlotRightHand ? _selItem->getMoveToCost(_inventorySlotRightHand) : -1;
\t\tint cL = _inventorySlotLeftHand ? _selItem->getMoveToCost(_inventorySlotLeftHand) : -1;
\t\tmc = (cR>=0 && cL>=0) ? std::min(cR,cL) : (cR>=0 ? cR : (cL>=0 ? cL : 0));
\t}"""

new_cost = """\tint mc = 0;
\tif (!_selfUsedInHand && _selItem->getSlot() && _selItem->getSlot()->getType() != INV_HAND) {
\t\tBattleItem *rw = _selUnit->getRightHandWeapon();
\t\tBattleItem *lw = _selUnit->getLeftHandWeapon();
\t\tbool freeR = _inventorySlotRightHand && r->canBePlacedIntoInventorySection(_inventorySlotRightHand)
\t\t\t&& !overlapItems(_selUnit, _selItem, _inventorySlotRightHand)
\t\t\t&& (!lw || !lw->getRules()->isBlockingBothHands());
\t\tbool freeL = _inventorySlotLeftHand && r->canBePlacedIntoInventorySection(_inventorySlotLeftHand)
\t\t\t&& !overlapItems(_selUnit, _selItem, _inventorySlotLeftHand)
\t\t\t&& (!rw || !rw->getRules()->isBlockingBothHands());
\t\tif (!freeR && !freeL) return -1;
\t\tint cR = freeR ? _selItem->getMoveToCost(_inventorySlotRightHand) : INT_MAX;
\t\tint cL = freeL ? _selItem->getMoveToCost(_inventorySlotLeftHand) : INT_MAX;
\t\tmc = std::min(cR, cL);
\t}"""

p("src/Battlescape/Inventory.cpp", old_cost, new_cost)
print("OK")
