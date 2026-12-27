import os
import sys

def patch_file(filepath, old_str, new_str, description):
    if not os.path.exists(filepath):
        print(f"[ОШИБКА] Файл не найден: {filepath}")
        return False

    with open(filepath, "r", encoding="utf-8") as f:
        content = f.read()

    if new_str in content:
        print(f"[ПРОПУСК] {filepath}: {description} (уже применено)")
        return True

    if old_str not in content:
        print(f"[ОШИБКА] {filepath}: не найден целевой блок для '{description}'")
        return False

    content = content.replace(old_str, new_str, 1)
    with open(filepath, "w", encoding="utf-8") as f:
        f.write(content)

    print(f"[ОК] {filepath}: {description}")
    return True


def main():
    success = True

    # 1. BattleUnit.h: добавляем объявления setHealth и setMana
    bu_h_old = """\t/// Sets the unit's energy.
\tvoid setEnergy(int energy);"""

    bu_h_new = """\t/// Sets the unit's energy.
\tvoid setEnergy(int energy);
\t/// Sets the unit's health.
\tvoid setHealth(int health);
\t/// Sets the unit's mana.
\tvoid setMana(int mana);"""

    success &= patch_file(
        os.path.join("src", "Savegame", "BattleUnit.h"),
        bu_h_old,
        bu_h_new,
        "Добавление объявлений setHealth и setMana"
    )

    # 2. BattleUnit.cpp: добавляем реализацию setHealth и setMana
    bu_cpp_old = """void BattleUnit::setEnergy(int energy)
{
\t_energy = energy;
}"""

    bu_cpp_new = """void BattleUnit::setEnergy(int energy)
{
\t_energy = energy;
}

/**
 * Set a specific amount of health.
 * @param health.
 */
void BattleUnit::setHealth(int health)
{
\t_health = Clamp(health, -UnitStats::OverkillMultipler * _stats.health, (int)_stats.health);
}

/**
 * Set a specific amount of mana.
 * @param mana.
 */
void BattleUnit::setMana(int mana)
{
\t_mana = Clamp(mana, 0, (int)_stats.mana);
}"""

    success &= patch_file(
        os.path.join("src", "Savegame", "BattleUnit.cpp"),
        bu_cpp_old,
        bu_cpp_new,
        "Добавление реализации setHealth и setMana"
    )

    # 3. Inventory.cpp: обновляем useOnSelf() для поддержки полного costUse (health, energy, morale, mana, stun)
    inv_cpp_old = """bool Inventory::useOnSelf() {
\tif (!_selItem || !_selUnit) return false;
\tint mc=0, uc=0, tot=getSelfUseCost(&mc, &uc);
\tif (tot < 0) { _warning->showMessage(_game->getLanguage()->getString("STR_CANNOT_PLACE_ITEM_INTO_THIS_SECTION")); return false; }
\tif (_selUnit->getTimeUnits() < tot) { _warning->showMessage(_game->getLanguage()->getString("STR_NOT_ENOUGH_TIME_UNITS")); return false; }
\tint h=_selItem->getHealQuantity(), pk=_selItem->getPainKillerQuantity(), st=_selItem->getStimulantQuantity();
\tBattleMediKitAction act = BMA_HEAL; UnitBodyPart bp = BODYPART_TORSO;
\tif (h>0 && (_selUnit->getFatalWounds()>0 || _selUnit->getHealth()<_selUnit->getBaseStats()->health)) {
\t\tint mw=0; for(int i=0;i<BODYPART_MAX;++i){ int w=_selUnit->getFatalWound((UnitBodyPart)i); if(w>mw){mw=w;bp=(UnitBodyPart)i;} }
\t} else if (st>0 && (_selUnit->getStunlevel()>0 || _selUnit->getEnergy()<_selUnit->getBaseStats()->stamina || _selUnit->getMana()<_selUnit->getBaseStats()->mana)) act = BMA_STIMULANT;
\telse if (pk>0 && _selUnit->getMorale()<100) act = BMA_PAINKILLER;
\telse if (h>0) act = BMA_HEAL; else if (st>0) act = BMA_STIMULANT; else act = BMA_PAINKILLER;
\t_selUnit->spendTimeUnits(tot);
\t_selfUsedInHand = true;
\tBattleAction a; a.actor=_selUnit; a.weapon=_selItem; a.type=BA_USE;
\tSavedBattleGame *sv = _game->getSavedGame()->getSavedBattle();
\tsv->getTileEngine()->medikitUse(&a, _selUnit, act, bp);"""

    inv_cpp_new = """bool Inventory::useOnSelf() {
\tif (!_selItem || !_selUnit) return false;
\tint mc=0, uc=0, tot=getSelfUseCost(&mc, &uc);
\tif (tot < 0) { _warning->showMessage(_game->getLanguage()->getString("STR_CANNOT_PLACE_ITEM_INTO_THIS_SECTION")); return false; }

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
\tsv->getTileEngine()->medikitUse(&a, _selUnit, act, bp);"""

    success &= patch_file(
        os.path.join("src", "Battlescape", "Inventory.cpp"),
        inv_cpp_old,
        inv_cpp_new,
        "Применение полного costUse в useOnSelf()"
    )

    if success:
        print("\nПатч успешно применён! Можно пересобирать проект.")
    else:
        print("\nВозникли ошибки при применении патча.")
        sys.exit(1)


if __name__ == "__main__":
    main()
