def p(f, a, b):
    s = open(f, encoding="utf-8").read()
    assert a in s, f + " not found"
    open(f, "w", encoding="utf-8").write(s.replace(a, b, 1))

target = """\t\t\t\t\t\t\t\tmoveItem(item, prevS, px, py);
\t\t\t\t\t\t\t\t_game->getMod()->getSoundByDepth(_depth, Mod::ITEM_DROP)->play();
\t\t\t\t\t\t\t\tdrawItems();
\t\t\t\t\t\t\t}
\t\t\t\t\t\t}"""

addition = target + """
\t\t\t\t\t\telse if (!didAction && slot->getType() == INV_SLOT)
\t\t\t\t\t\t{
\t\t\t\t\t\t\tBattleItem *rw = _selUnit->getRightHandWeapon();
\t\t\t\t\t\t\tBattleItem *lw = _selUnit->getLeftHandWeapon();
\t\t\t\t\t\t\tconst RuleItem *ir = item->getRules();
\t\t\t\t\t\t\tbool freeR = _inventorySlotRightHand && ir->canBePlacedIntoInventorySection(_inventorySlotRightHand)
\t\t\t\t\t\t\t\t&& !overlapItems(_selUnit, item, _inventorySlotRightHand)
\t\t\t\t\t\t\t\t&& (!lw || !lw->getRules()->isBlockingBothHands())
\t\t\t\t\t\t\t\t&& (!ir->isBlockingBothHands() || !lw);
\t\t\t\t\t\t\tbool freeL = _inventorySlotLeftHand && ir->canBePlacedIntoInventorySection(_inventorySlotLeftHand)
\t\t\t\t\t\t\t\t&& !overlapItems(_selUnit, item, _inventorySlotLeftHand)
\t\t\t\t\t\t\t\t&& (!rw || !rw->getRules()->isBlockingBothHands())
\t\t\t\t\t\t\t\t&& (!ir->isBlockingBothHands() || !rw);
\t\t\t\t\t\t\tif (!freeR && !freeL)
\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t_warning->showMessage(_game->getLanguage()->getString("STR_CANNOT_PLACE_ITEM_INTO_THIS_SECTION"));
\t\t\t\t\t\t\t}
\t\t\t\t\t\t\telse
\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\tint cR = freeR ? item->getMoveToCost(_inventorySlotRightHand) : INT_MAX;
\t\t\t\t\t\t\t\tint cL = freeL ? item->getMoveToCost(_inventorySlotLeftHand) : INT_MAX;
\t\t\t\t\t\t\t\tRuleInventory *destHand = (cR <= cL) ? _inventorySlotRightHand : _inventorySlotLeftHand;
\t\t\t\t\t\t\t\tint cost = std::min(cR, cL);
\t\t\t\t\t\t\t\tif (_tu && !_selUnit->spendTimeUnits(cost))
\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\t_warning->showMessage(_game->getLanguage()->getString("STR_NOT_ENOUGH_TIME_UNITS"));
\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\telse
\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\tmoveItem(item, destHand, 0, 0);
\t\t\t\t\t\t\t\t\t_game->getMod()->getSoundByDepth(_depth, Mod::ITEM_DROP)->play();
\t\t\t\t\t\t\t\t\tdrawItems();
\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t}
\t\t\t\t\t\t}"""

p("src/Battlescape/Inventory.cpp", target, addition)
print("Shift-equip to hand patch applied!")

