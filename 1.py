def p(f, a, b):
    s = open(f, encoding="utf-8").read()
    assert a in s, f + " not found"
    open(f, "w", encoding="utf-8").write(s.replace(a, b, 1))

old_hand_branch = """\t\t\t\t\t\tif (!didAction && slot->getType() == INV_HAND && item->getPrevSlot() != nullptr)
\t\t\t\t\t\t{
\t\t\t\t\t\t\tconst RuleInventory *prevS = item->getPrevSlot();
\t\t\t\t\t\t\tint px = item->getPrevSlotX();
\t\t\t\t\t\t\tint py = item->getPrevSlotY();
\t\t\t\t\t\t\tif (!item->getRules()->canBePlacedIntoInventorySection(prevS))
\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t_warning->showMessage(_game->getLanguage()->getString("STR_CANNOT_PLACE_ITEM_INTO_THIS_SECTION"));
\t\t\t\t\t\t\t}
\t\t\t\t\t\t\telse if (overlapItems(_selUnit, item, prevS, px, py) || !prevS->fitItemInSlot(item->getRules(), px, py))
\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t_warning->showMessage(_game->getLanguage()->getString("STR_NOT_ENOUGH_SPACE"));
\t\t\t\t\t\t\t}
\t\t\t\t\t\t\telse if (_tu && !_selUnit->spendTimeUnits(item->getMoveToCost(prevS)))
\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t_warning->showMessage(_game->getLanguage()->getString("STR_NOT_ENOUGH_TIME_UNITS"));
\t\t\t\t\t\t\t}
\t\t\t\t\t\t\telse
\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\tmoveItem(item, prevS, px, py);
\t\t\t\t\t\t\t\t_game->getMod()->getSoundByDepth(_depth, Mod::ITEM_DROP)->play();
\t\t\t\t\t\t\t\tdrawItems();
\t\t\t\t\t\t\t}
\t\t\t\t\t\t}"""

new_hand_branch = """\t\t\t\t\t\tif (!didAction && slot->getType() == INV_HAND)
\t\t\t\t\t\t{
\t\t\t\t\t\t\tbool stowed = false;
\t\t\t\t\t\t\tstd::string stowWarning = "STR_NOT_ENOUGH_SPACE";
\t\t\t\t\t\t\t// 1. Try returning to previous slot if remembered
\t\t\t\t\t\t\tif (item->getPrevSlot() != nullptr)
\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\tconst RuleInventory *prevS = item->getPrevSlot();
\t\t\t\t\t\t\t\tint px = item->getPrevSlotX();
\t\t\t\t\t\t\t\tint py = item->getPrevSlotY();
\t\t\t\t\t\t\t\tif (item->getRules()->canBePlacedIntoInventorySection(prevS) &&
\t\t\t\t\t\t\t\t\t!overlapItems(_selUnit, item, prevS, px, py) &&
\t\t\t\t\t\t\t\t\tprevS->fitItemInSlot(item->getRules(), px, py))
\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\tif (!_tu || _selUnit->spendTimeUnits(item->getMoveToCost(prevS)))
\t\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\t\tmoveItem(item, prevS, px, py);
\t\t\t\t\t\t\t\t\t\t_game->getMod()->getSoundByDepth(_depth, Mod::ITEM_DROP)->play();
\t\t\t\t\t\t\t\t\t\tdrawItems();
\t\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\t\telse
\t\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\t\t_warning->showMessage(_game->getLanguage()->getString("STR_NOT_ENOUGH_TIME_UNITS"));
\t\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\t\tstowed = true;
\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t// 2. Otherwise find best suitable INV_SLOT (default slot -> category order -> lowest TU cost)
\t\t\t\t\t\t\tif (!stowed)
\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\tconst RuleInventory *defSlot = item->getRules()->getDefaultInventorySlot();
\t\t\t\t\t\t\t\tif (defSlot && defSlot->getType() == INV_SLOT)
\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\tstowed = fitItem(defSlot, item, stowWarning);
\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\tif (!stowed && stowWarning != "STR_NOT_ENOUGH_TIME_UNITS")
\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\tauto *cat = item->getRules()->getFirstCategoryWithInvOrder(_game->getMod());
\t\t\t\t\t\t\t\t\tif (cat)
\t\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\t\tfor (const auto &sName : cat->getInvOrder())
\t\t\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\t\t\tRuleInventory *cSlot = _game->getMod()->getInventory(sName, false);
\t\t\t\t\t\t\t\t\t\t\tif (cSlot && cSlot->getType() == INV_SLOT)
\t\t\t\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\t\t\t\tstowed = fitItem(cSlot, item, stowWarning);
\t\t\t\t\t\t\t\t\t\t\t\tif (stowed || stowWarning == "STR_NOT_ENOUGH_TIME_UNITS") break;
\t\t\t\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\tif (!stowed && stowWarning != "STR_NOT_ENOUGH_TIME_UNITS")
\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\tconst RuleInventory *bestSlot = nullptr;
\t\t\t\t\t\t\t\t\tint bestCost = INT_MAX;
\t\t\t\t\t\t\t\t\tstd::string tmpWarn;
\t\t\t\t\t\t\t\t\tfor (const auto &sName : _game->getMod()->getInvsList())
\t\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\t\tRuleInventory *cand = _game->getMod()->getInventory(sName, true);
\t\t\t\t\t\t\t\t\t\tif (cand && cand->getType() == INV_SLOT && fitItem(cand, item, tmpWarn, true))
\t\t\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\t\t\tint c = item->getMoveToCost(cand);
\t\t\t\t\t\t\t\t\t\t\tif (c < bestCost)
\t\t\t\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\t\t\t\tbestCost = c;
\t\t\t\t\t\t\t\t\t\t\t\tbestSlot = cand;
\t\t\t\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\t\tif (bestSlot)
\t\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\t\tstowed = fitItem(bestSlot, item, stowWarning);
\t\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t\tif (!stowed)
\t\t\t\t\t\t\t\t{
\t\t\t\t\t\t\t\t\t_warning->showMessage(_game->getLanguage()->getString(stowWarning));
\t\t\t\t\t\t\t\t}
\t\t\t\t\t\t\t}
\t\t\t\t\t\t}"""

p("src/Battlescape/Inventory.cpp", old_hand_branch, new_hand_branch)
print("Shift-stow from hand patch applied!")
