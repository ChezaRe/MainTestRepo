from pathlib import Path

def ff(n):
    for b in [Path.cwd(), Path(__file__).resolve().parent, Path(r"C:\MainTestRepo"), Path.home() / "Desktop"]:
        if b.exists():
            for p in b.rglob("*"):
                if p.is_file() and p.name.lower() == n.lower(): return p
    raise FileNotFoundError(n)

def ed(p, fn):
    raw = p.read_bytes(); eol = "\r\n" if b"\r\n" in raw else "\n"
    t = raw.decode("utf-8").replace("\r\n", "\n"); nt = fn(t)
    if nt != t: p.write_bytes(nt.replace("\n", eol).encode("utf-8")); print("[FIXED]", p)

IH = ff("InventoryState.h")
IC = IH.with_name("InventoryState.cpp")
INV_C = ff("Inventory.cpp")

# 1. Добавляем поля кэша для карточки-подсказки в InventoryState.h (убираем лаги при движении мыши)
ed(IH, lambda t: t if "_shCacheItem" in t else t.replace(
    "std::vector<Text*> _shL, _shV;",
    "std::vector<Text*> _shL, _shV;\n\tconst BattleItem *_shCacheItem = nullptr;\n\tint _shCacheH = -1, _shCacheS = -1, _shCacheP = -1, _shCacheHp = -1;",
    1,
))

# 2. Оптимизируем InventoryState.cpp (кэш отрисовки + мгновенное скрытие при уходе с куклы)
def patch_ic(t: str) -> str:
    t = t.replace(
        '\t\tif (_selfTip) { _txtItem->setText(""); _selfTip = false; }',
        '\t\thideSelfBox();\n\t\tif (_selfTip) { _txtItem->setText(""); _selfTip = false; }',
        1,
    )
    t = t.replace(
        "\tfor (size_t i = 0; i < _shL.size(); ++i) { _shL[i]->setVisible(false); _shV[i]->setVisible(false); }",
        "\tfor (size_t i = 0; i < _shL.size(); ++i) { _shL[i]->setVisible(false); _shV[i]->setVisible(false); }\n\t_shCacheItem = nullptr; _shCacheH = -1;",
        1,
    )
    old_upd_head = """void InventoryState::updSelfBox(BattleItem *it, int tot, int mc, int uc) {
\t(void)tot; (void)mc; (void)uc;
\tif (!it || !_shBg) { hideSelfBox(); return; }
\tconst RuleItem *r = it->getRules(); const BattleUnit *u = _inv->getSelectedUnit();"""

    new_upd_head = """void InventoryState::updSelfBox(BattleItem *it, int tot, int mc, int uc) {
\t(void)tot; (void)mc; (void)uc;
\tif (!it || !_shBg) { hideSelfBox(); return; }
\tconst BattleUnit *u = _inv->getSelectedUnit();
\tint curHp = u ? u->getHealth() : 0;
\tif (_shBg->getVisible() && _shCacheItem == it &&
\t\t_shCacheH == it->getHealQuantity() && _shCacheS == it->getStimulantQuantity() &&
\t\t_shCacheP == it->getPainKillerQuantity() && _shCacheHp == curHp) {
\t\treturn;
\t}
\t_shCacheItem = it;
\t_shCacheH = it->getHealQuantity();
\t_shCacheS = it->getStimulantQuantity();
\t_shCacheP = it->getPainKillerQuantity();
\t_shCacheHp = curHp;
\tconst RuleItem *r = it->getRules();"""

    if "_shCacheItem == it" not in t:
        t = t.replace(old_upd_head, new_upd_head, 1)
    return t

ed(IC, patch_ic)

# 3. Исправляем ПКМ после серии Shift+клик в Inventory.cpp (списываем returnCost TU или оставляем в руке)
def patch_inv_c(t: str) -> str:
    old_rmb = """\t\telse
\t\t{
\t\t\tif (_selItem->getSlot()->getType() == INV_GROUND)
\t\t\t{
\t\t\t\t_stackLevel[_selItem->getSlotX()][_selItem->getSlotY()] += 1;
\t\t\t}
\t\t\t// Return item to original position
\t\t\tsetSelectedItem(0);
\t\t}"""

    new_rmb = """\t\telse
\t\t{
\t\t\tif (_selfUsedInHand && _origUseSlot && _origUseSlot->getType() != INV_HAND && _selItem->getSlot() && _selItem->getSlot()->getType() != INV_HAND)
\t\t\t{
\t\t\t\tint retCost = _selItem->getMoveToCost(_origUseSlot);
\t\t\t\tif (_tu && !_selUnit->spendTimeUnits(retCost))
\t\t\t\t{
\t\t\t\t\tconst RuleItem *r = _selItem->getRules();
\t\t\t\t\tBattleItem *rw = _selUnit->getRightHandWeapon();
\t\t\t\t\tBattleItem *lw = _selUnit->getLeftHandWeapon();
\t\t\t\t\tbool freeR = _inventorySlotRightHand && r->canBePlacedIntoInventorySection(_inventorySlotRightHand) && !overlapItems(_selUnit, _selItem, _inventorySlotRightHand) && (!lw || (!lw->getRules()->isBlockingBothHands() && !r->isBlockingBothHands()));
\t\t\t\t\tbool freeL = _inventorySlotLeftHand && r->canBePlacedIntoInventorySection(_inventorySlotLeftHand) && !overlapItems(_selUnit, _selItem, _inventorySlotLeftHand) && (!rw || (!rw->getRules()->isBlockingBothHands() && !r->isBlockingBothHands()));
\t\t\t\t\tRuleInventory *dh = freeR ? _inventorySlotRightHand : (freeL ? _inventorySlotLeftHand : nullptr);
\t\t\t\t\tif (dh) moveItem(_selItem, dh, 0, 0);
\t\t\t\t\tsetSelectedItem(0);
\t\t\t\t\t_warning->showMessage(_game->getLanguage()->getString("STR_NOT_ENOUGH_TIME_UNITS"));
\t\t\t\t\tInteractiveSurface::mouseClick(action, state);
\t\t\t\t\treturn;
\t\t\t\t}
\t\t\t}
\t\t\tif (_selItem->getSlot()->getType() == INV_GROUND)
\t\t\t{
\t\t\t\t_stackLevel[_selItem->getSlotX()][_selItem->getSlotY()] += 1;
\t\t\t}
\t\t\t// Return item to original position
\t\t\tsetSelectedItem(0);
\t\t}"""

    if "_selfUsedInHand && _origUseSlot" not in t:
        t = t.replace(old_rmb, new_rmb, 1)
    return t

ed(INV_C, patch_inv_c)
print("Done!")
