import re
from pathlib import Path

NEW_METHOD = """bool SavedGame::isSafeToSell(const RuleItem* item, const Mod* mod) const
{
\tif (!item || !mod) return false;
\tif (item->getSafeToSell() == 0) return false;
\tif (item->getSafeToSell() == 1) return true;
\tBattleType bt = item->getBattleType();
\tif (bt != BT_NONE && bt != BT_CORPSE)
\t{
\t\tif (bt != BT_FLARE || item->getFuseTimerType() != BFT_NONE || item->getPower() != 0 || item->isDamageTypeSet() || item->getSpecialType() != -1)
\t\t{
\t\t\treturn false;
\t\t}
\t}
\tif (mod->isArmorStorageItem(item) || mod->isCraftWeaponStorageItem(item) || item->getVehicleUnit() != nullptr) return false;
\tif (item->getSize() < 0 || item->getMonthlySalary() != 0 || item->getMonthlyMaintenance() != 0) return false;
\tif (isResearchable(item, mod)) return false;
\tfor (const auto* base : _bases)
\t\tfor (const auto* r : base->getResearch())
\t\t\tif (r->getRules() && r->getRules()->needItem() && r->getRules()->getNeededItem() == item) return false;
\tfor (const auto& mName : mod->getManufactureList())
\t\tif (const auto* m = mod->getManufacture(mName, false))
\t\t\tif (m->getRequiredItems().count(item)) return false;
\tfor (const auto& tName : mod->getSoldierTransformationList())
\t\tif (const auto* t = mod->getSoldierTransformation(tName, false))
\t\t\tif (t->getRequiredItems().count(item->getType())) return false;
\tfor (const auto& fName : mod->getBaseFacilitiesList())
\t\tif (const auto* f = mod->getBaseFacility(fName, false))
\t\t\tif (f->getBuildCostItems().count(item->getType())) return false;
\treturn true;
}"""

def find_saved_game_cpp(start_dir: Path) -> Path:
    candidates = [
        start_dir / "src" / "Savegame" / "SavedGame.cpp",
        start_dir / "SavedGame.cpp",
        start_dir.parent / "src" / "Savegame" / "SavedGame.cpp",
    ]
    for path in candidates:
        if path.is_file():
            return path
    raise FileNotFoundError("Не удалось найти src/Savegame/SavedGame.cpp. Запустите скрипт из корня репозитория или папки src/Savegame.")

def main():
    script_dir = Path(__file__).resolve().parent
    target_file = find_saved_game_cpp(script_dir)
    print(f"Найден файл: {target_file}")

    content = target_file.read_text(encoding="utf-8")
    newline = "\r\n" if "\r\n" in content else "\n"

    pattern = re.compile(
        r"bool SavedGame::isSafeToSell\(const RuleItem\*\s*item,\s*const Mod\*\s*mod\)\s*const\s*\{.*?\n\}",
        re.DOTALL
    )

    if not pattern.search(content):
        raise RuntimeError("Не найден метод SavedGame::isSafeToSell в SavedGame.cpp.")

    backup_file = target_file.with_suffix(".cpp.bak")
    backup_file.write_text(content, encoding="utf-8")

    formatted_method = NEW_METHOD.replace("\n", newline)
    updated_content, count = pattern.subn(lambda _: formatted_method, content, count=1)

    if count == 1:
        target_file.write_text(updated_content, encoding="utf-8")
        print(f"[OK] SavedGame::isSafeToSell успешно обновлён. Бэкап: {backup_file.name}")
    else:
        print("[!] Замена не выполнена.")

if __name__ == "__main__":
    main()
