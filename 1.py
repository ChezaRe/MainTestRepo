import os, sys

def patch(path, old, new, desc):
    if not os.path.exists(path):
        print(f"[ERR] Нет файла: {path}"); return False
    txt = open(path, "r", encoding="utf-8").read()
    if new in txt:
        print(f"[SKIP] {path}: {desc}"); return True
    if old not in txt:
        print(f"[ERR] {path}: не найден блок ({desc})"); return False
    open(path, "w", encoding="utf-8").write(txt.replace(old, new, 1))
    print(f"[OK] {path}: {desc}"); return True

ok = True

# 1. SellState.cpp: добавляем STR_FILTER_SAFE_TO_SELL в оба места формирования _cats и в updateList()
ok &= patch(
    "src/Basescape/SellState.cpp",
    """\t_cats.push_back("STR_ALL_ITEMS");
\t_cats.push_back("STR_FILTER_HIDDEN");""",
    """\t_cats.push_back("STR_ALL_ITEMS");
\t_cats.push_back("STR_FILTER_HIDDEN");
\tif (Options::oxceHighlightSafeToSell)
\t{
\t\t_cats.push_back("STR_FILTER_SAFE_TO_SELL");
\t}""",
    "SellState основной список категорий"
)

ok &= patch(
    "src/Basescape/SellState.cpp",
    """\t\tif (_game->getMod()->getDisplayCustomCategories() == 1)
\t\t{
\t\t\t_cats.clear();
\t\t\t_cats.push_back("STR_ALL_ITEMS");
\t\t\t_cats.push_back("STR_FILTER_HIDDEN");""",
    """\t\tif (_game->getMod()->getDisplayCustomCategories() == 1)
\t\t{
\t\t\t_cats.clear();
\t\t\t_cats.push_back("STR_ALL_ITEMS");
\t\t\t_cats.push_back("STR_FILTER_HIDDEN");
\t\t\tif (Options::oxceHighlightSafeToSell)
\t\t\t{
\t\t\t\t_cats.push_back("STR_FILTER_SAFE_TO_SELL");
\t\t\t}""",
    "SellState кастомные категории"
)

ok &= patch(
    "src/Basescape/SellState.cpp",
    """\tbool categoryHidden = (selectedCategory == "STR_FILTER_HIDDEN");""",
    """\tbool categoryHidden = (selectedCategory == "STR_FILTER_HIDDEN");
\tbool categorySafeToSell = (selectedCategory == "STR_FILTER_SAFE_TO_SELL");""",
    "SellState флаг categorySafeToSell"
)

ok &= patch(
    "src/Basescape/SellState.cpp",
    """\t\t// filter
\t\tif (categoryHidden)
\t\t{
\t\t\tbool hidden = isHidden(i);
\t\t\tif (!hidden)
\t\t\t{
\t\t\t\tcontinue;
\t\t\t}
\t\t}""",
    """\t\t// filter
\t\tif (categoryHidden)
\t\t{
\t\t\tbool hidden = isHidden(i);
\t\t\tif (!hidden)
\t\t\t{
\t\t\t\tcontinue;
\t\t\t}
\t\t}
\t\telse if (categorySafeToSell)
\t\t{
\t\t\tif (_items[i].type != TRANSFER_ITEM || !_game->getSavedGame()->isSafeToSell((const RuleItem*)_items[i].rule, _game->getMod()))
\t\t\t{
\t\t\t\tcontinue;
\t\t\t}
\t\t}""",
    "SellState фильтрация в updateList"
)

# 2. TransferItemsState.cpp: добавляем STR_FILTER_SAFE_TO_SELL в оба места формирования _cats и в updateList()
ok &= patch(
    "src/Basescape/TransferItemsState.cpp",
    """\t_cats.push_back("STR_ALL_ITEMS");
\t_cats.push_back("STR_ITEMS_AT_DESTINATION");""",
    """\t_cats.push_back("STR_ALL_ITEMS");
\t_cats.push_back("STR_ITEMS_AT_DESTINATION");
\tif (Options::oxceHighlightSafeToSell)
\t{
\t\t_cats.push_back("STR_FILTER_SAFE_TO_SELL");
\t}""",
    "TransferItemsState основной список категорий"
)

ok &= patch(
    "src/Basescape/TransferItemsState.cpp",
    """\t\tif (_game->getMod()->getDisplayCustomCategories() == 1)
\t\t{
\t\t\t_cats.clear();
\t\t\t_cats.push_back("STR_ALL_ITEMS");
\t\t\t_cats.push_back("STR_ITEMS_AT_DESTINATION");""",
    """\t\tif (_game->getMod()->getDisplayCustomCategories() == 1)
\t\t{
\t\t\t_cats.clear();
\t\t\t_cats.push_back("STR_ALL_ITEMS");
\t\t\t_cats.push_back("STR_ITEMS_AT_DESTINATION");
\t\t\tif (Options::oxceHighlightSafeToSell)
\t\t\t{
\t\t\t\t_cats.push_back("STR_FILTER_SAFE_TO_SELL");
\t\t\t}""",
    "TransferItemsState кастомные категории"
)

ok &= patch(
    "src/Basescape/TransferItemsState.cpp",
    """\tbool onlyItemsAtDestination = (cat == "STR_ITEMS_AT_DESTINATION");""",
    """\tbool onlyItemsAtDestination = (cat == "STR_ITEMS_AT_DESTINATION");
\tbool categorySafeToSell = (cat == "STR_FILTER_SAFE_TO_SELL");""",
    "TransferItemsState флаг categorySafeToSell"
)

ok &= patch(
    "src/Basescape/TransferItemsState.cpp",
    """\t\t// filter
\t\tif (categoryResearched || categoryResearchable""",
    """\t\t// filter
\t\tif (categorySafeToSell)
\t\t{
\t\t\tif (_items[i].type != TRANSFER_ITEM || !_game->getSavedGame()->isSafeToSell((const RuleItem*)_items[i].rule, _game->getMod()))
\t\t\t{
\t\t\t\tcontinue;
\t\t\t}
\t\t}
\t\telse if (categoryResearched || categoryResearchable""",
    "TransferItemsState фильтрация в updateList"
)

# 3. Локализация Chezare (ru.yml и en-US.yml)
for path, label in [
    ("bin/common/Language/chezare/ru.yml", "На продажу (изучено)"),
    ("bin/common/Language/chezare/en-US.yml", "Safe to sell (researched)")
]:
    if os.path.exists(path):
        txt = open(path, "r", encoding="utf-8").read()
        if "STR_FILTER_SAFE_TO_SELL:" not in txt:
            txt = txt.rstrip() + f'\n  STR_FILTER_SAFE_TO_SELL: "{label}"\n'
            open(path, "w", encoding="utf-8").write(txt)
            print(f"[OK] {path}: добавлен перевод STR_FILTER_SAFE_TO_SELL")

sys.exit(0 if ok else 1)
