import re
from pathlib import Path

def find_file(name: str) -> Path:
    for base in [Path.cwd(), Path(__file__).resolve().parent, Path(r"C:\MainTestRepo"), Path.home() / "Desktop"]:
        if not base.exists():
            continue
        for p in base.rglob("*"):
            if p.is_file() and p.name.lower() == name.lower():
                return p
    raise FileNotFoundError(f"Файл {name} не найден")

INV_CPP = find_file("Inventory.cpp")
raw = INV_CPP.read_bytes()
eol = "\r\n" if b"\r\n" in raw else "\n"
txt = raw.decode("utf-8").replace("\r\n", "\n")

NEW_USE_ON_SELF = """bool Inventory::useOnSelf() {
\tif (!_selItem || !_selUnit) return false;
\tint mc=0, uc=0, tot=getSelfUseCost(&mc, &uc);
\tif (tot < 0) { _warning->showMessage(_game->getLanguage()->getString("STR_CANNOT_PLACE_ITEM_INTO_THIS_SECTION")); return false; }

\tconst RuleInventory *origSlot = _origUseSlot ? _origUseSlot : _selItem->getSlot();
\tint origX = _origUseSlot ? _origUseX : _selItem->getSlotX();
\tint origY = _origUseSlot ? _origUseY : _selItem->getSlotY();
\tbool currentlyNotInHand = (_selItem->getSlot() && _selItem->getSlot()->getType() != INV_HAND);
\tbool originallyNotInHand = (origSlot && origSlot->getType() != INV_HAND);
\tbool shiftPressed = _game->isShiftPressed();
\tRuleInventory *destHand = nullptr;

\tif (currentlyNotInHand) {
\t\tconst RuleItem *r = _selItem->getRules();
\t\tBattleItem *rw = _selUnit->getRightHandWeapon();
\t\tBattleItem *lw = _selUnit->getLeftHandWeapon();
\t\tbool freeR = _inventorySlotRightHand && r->canBePlacedIntoInventorySection(_inventorySlotRightHand)
\t\t\t&& !overlapItems(_selUnit, _selItem, _inventorySlotRightHand)
\t\t\t&& (!lw || (!lw->getRules()->isBlockingBothHands() && !r->isBlockingBothHands()));
\t\tbool freeL = _inventorySlotLeftHand && r->canBePlacedIntoInventorySection(_inventorySlotLeftHand)
\t\t\t&& !overlapItems(_selUnit, _selItem, _inventorySlotLeftHand)
\t\t\t&& (!rw || (!rw->getRules()->isBlockingBothHands() && !r->isBlockingBothHands()));
\t\tif (!freeR && !freeL) {
\t\t\t_warning->showMessage(_game->getLanguage()->getString("STR_CANNOT_PLACE_ITEM_INTO_THIS_SECTION"));
\t\t\treturn false;
\t\t}
\t\tint cR = freeR ? _selItem->getMoveToCost(_inventorySlotRightHand) : INT_MAX;
\t\tint cL = freeL ? _selItem->getMoveToCost(_inventorySlotLeftHand) : INT_MAX;
\t\tdestHand = (cR <= cL) ? _inventorySlotRightHand : _inventorySlotLeftHand;
\t}

\tBattleAction a;
\ta.actor = _selUnit;
\ta.weapon = _selItem;
\ta.type = BA_USE;
\ta.updateTU();
\ta.Time += mc;

\tif (!a.spendTU(&a.result)) {
\t\tif (!a.result.empty()) {
\t\t\t_warning->showMessage(_game->getLanguage()->getString(a.result));
\t\t}
\t\treturn false;
\t}

\t// При обычном клике (без Shift) физически перемещаем предмет в свободную руку;
\t// при Shift+клик имитируем взятие в руку (списываем mc TU, но оставляем предмет на курсоре)
\tif (!shiftPressed && currentlyNotInHand && destHand) {
\t\tmoveItem(_selItem, destHand, 0, 0);
\t}

\tif (a.Health < 0 && _selUnit->getHealth() > _selUnit->getBaseStats()->health) {
\t\t_selUnit->setHealth(_selUnit->getBaseStats()->health);
\t}
\tif (a.Energy < 0 && _selUnit->getEnergy() > _selUnit->getBaseStats()->stamina) {
\t\t_selUnit->setEnergy(_selUnit->getBaseStats()->stamina);
\t}
\tif (a.Morale < 0) {
\t\t_selUnit->moraleChange(0);
\t}
\tif (a.Mana < 0 && _selUnit->getMana() > _selUnit->getBaseStats()->mana) {
\t\t_selUnit->setMana(_selUnit->getBaseStats()->mana);
\t}
\tif (a.Stun < 0 && _selUnit->getStunlevel() < 0) {
\t\t_selUnit->healStun(0);
\t}

\t_selfUsedInHand = true;
\tint h=_selItem->getHealQuantity(), pk=_selItem->getPainKillerQuantity(), st=_selItem->getStimulantQuantity();
\tBattleMediKitAction act = BMA_HEAL; UnitBodyPart bp = BODYPART_TORSO;
\tif (h>0 && (_selUnit->getFatalWounds()>0 || _selUnit->getHealth()<_selUnit->getBaseStats()->health)) {
\t\tint mw=0; for(int i=0;i<BODYPART_MAX;++i){ int w=_selUnit->getFatalWound((UnitBodyPart)i); if(w>mw){mw=w;bp=(UnitBodyPart)i;} }
\t} else if (st>0 && (_selUnit->getStunlevel()>0 || _selUnit->getEnergy()<_selUnit->getBaseStats()->stamina || _selUnit->getMana()<_selUnit->getBaseStats()->mana)) act = BMA_STIMULANT;
\telse if (pk>0 && _selUnit->getMorale()<100) act = BMA_PAINKILLER;
\telse if (h>0) act = BMA_HEAL; else if (st>0) act = BMA_STIMULANT; else act = BMA_PAINKILLER;

\tSavedBattleGame *sv = _game->getSavedGame()->getSavedBattle();
\tsv->getTileEngine()->medikitUse(&a, _selUnit, act, bp);
\tBattleItem *it = _selItem;
\tsv->getTileEngine()->medikitRemoveIfEmpty(&a);
\tbool ex = std::find(sv->getItems()->begin(), sv->getItems()->end(), it) != sv->getItems()->end();

\tif (!ex) {
\t\t_selItem = 0;
\t\t_origUseSlot = nullptr;
\t\t_selection->clear();
\t\tif (originallyNotInHand && origSlot && origSlot->getType() == INV_GROUND) arrangeGround();
\t\telse drawItems();
\t\tif (_tu) drawGridLabels(!Options::oxceDisableInventoryTuCost);
\t}
\telse if (shiftPressed) {
\t\t// Shift + клик: предмет остаётся на курсоре для повторного применения без повторного списания mc
\t\tdrawSelectedItem();
\t\tdrawItems();
\t\tif (_tu) drawGridLabels(!Options::oxceDisableInventoryTuCost);
\t}
\telse if (originallyNotInHand && origSlot) {
\t\tint returnCost = it->getMoveToCost(origSlot);
\t\tbool isInHandNow = (it->getSlot() && it->getSlot()->getType() == INV_HAND);
\t\tbool canFitBack = (origSlot->getType() == INV_GROUND) ||
\t\t\t(it->getRules()->canBePlacedIntoInventorySection(origSlot) &&
\t\t\t !overlapItems(_selUnit, it, origSlot, origX, origY) &&
\t\t\t origSlot->fitItemInSlot(it->getRules(), origX, origY));

\t\tif (canFitBack && (!_tu || _selUnit->spendTimeUnits(returnCost))) {
\t\t\tif (isInHandNow) {
\t\t\t\tmoveItem(it, origSlot, (origSlot->getType() == INV_GROUND) ? 0 : origX, (origSlot->getType() == INV_GROUND) ? 0 : origY);
\t\t\t}
\t\t\telse if (origSlot->getType() == INV_GROUND) {
\t\t\t\t_stackLevel[origX][origY] += 1;
\t\t\t}
\t\t\tsetSelectedItem(0);
\t\t\tplaySound(Mod::ITEM_DROP);
\t\t\tif (origSlot->getType() == INV_GROUND) {
\t\t\t\tarrangeGround();
\t\t\t}
\t\t}
\t\telse {
\t\t\t// Не хватает TU на возврат из руки в исходный слот — переносим в свободную руку
\t\t\tif (!isInHandNow && destHand) {
\t\t\t\tmoveItem(it, destHand, 0, 0);
\t\t\t}
\t\t\tsetSelectedItem(0);
\t\t\tif (canFitBack) {
\t\t\t\t_warning->showMessage(_game->getLanguage()->getString("STR_NOT_ENOUGH_TIME_UNITS"));
\t\t\t}
\t\t}
\t}
\telse {
\t\tdrawSelectedItem();
\t\tdrawItems();
\t\tif (_tu) drawGridLabels(!Options::oxceDisableInventoryTuCost);
\t}
\treturn true;
}

"""

start_idx = txt.find("bool Inventory::useOnSelf()")
end_idx = txt.find("bool Inventory::trySwapItems(")

if start_idx != -1 and end_idx != -1 and start_idx < end_idx:
    txt = txt[:start_idx] + NEW_USE_ON_SELF + txt[end_idx:]
    INV_CPP.write_bytes(txt.replace("\n", eol).encode("utf-8"))
    print("[PATCHED]", INV_CPP)
else:
    print("[ERROR] Границы функций useOnSelf / trySwapItems не найдены.")
