import os
import re
import sys

def read_file(path):
    with open(path, 'r', encoding='utf-8') as f:
        return f.read()

def write_file(path, content):
    with open(path, 'w', encoding='utf-8', newline='') as f:
        f.write(content)

def resolve_git_conflicts_keep_theirs(content, file_label):
    pattern = re.compile(
        r'<<<<<<< HEAD\r?\n.*?\r?\n=======\r?\n(.*?)\r?\n>>>>>>> [0-9a-fA-F]+\r?\n',
        re.DOTALL
    )
    new_content, count = pattern.subn(r'\1\n', content)
    if count > 0:
        print(f"[OK] {file_label}: разрешено конфликтов слияния: {count}")
    return new_content

def patch_purchase_state():
    path = os.path.join("src", "Basescape", "PurchaseState.cpp")
    if not os.path.exists(path):
        print(f"[SKIP] Не найден: {path}")
        return
    content = read_file(path)
    orig = content

    content = resolve_git_conflicts_keep_theirs(content, path)

    dup_line = '\tif (s_pRest) { s_pRest = false; auto it = std::find(_cats.begin(), _cats.end(), s_pCat); if (it != _cats.end()) _cbxCategory->setSelected(std::distance(_cats.begin(), it)); if (!s_pSrch.empty()) { _btnQuickSearch->setText(s_pSrch); _btnQuickSearch->setVisible(true); } }'
    for sep in ('\r\n', '\n'):
        double_block = dup_line + sep + dup_line
        if double_block in content:
            content = content.replace(double_block, dup_line)
            print(f"[OK] {path}: удалён дубликат восстановления фильтра")

    if content != orig:
        write_file(path, content)

def patch_sell_state():
    path = os.path.join("src", "Basescape", "SellState.cpp")
    if not os.path.exists(path):
        print(f"[SKIP] Не найден: {path}")
        return
    content = read_file(path)
    orig = content

    content = resolve_git_conflicts_keep_theirs(content, path)

    dup_line = '\tif (s_sRest) { s_sRest = false; auto it = std::find(_cats.begin(), _cats.end(), s_sCat); if (it != _cats.end()) _cbxCategory->setSelected(std::distance(_cats.begin(), it)); if (!s_sSrch.empty()) { _btnQuickSearch->setText(s_sSrch); _btnQuickSearch->setVisible(true); } _currentSort = s_sSort; }'
    for sep in ('\r\n', '\n'):
        double_block = dup_line + sep + dup_line
        if double_block in content:
            content = content.replace(double_block, dup_line)
            print(f"[OK] {path}: удалён дубликат восстановления фильтра")

    if content != orig:
        write_file(path, content)

def patch_saved_game():
    path = os.path.join("src", "Savegame", "SavedGame.cpp")
    if not os.path.exists(path):
        print(f"[SKIP] Не найден: {path}")
        return
    content = read_file(path)
    orig = content

    content = resolve_git_conflicts_keep_theirs(content, path)

    if content != orig:
        write_file(path, content)

def patch_basescape_state():
    path = os.path.join("src", "Basescape", "BasescapeState.cpp")
    if not os.path.exists(path):
        print(f"[SKIP] Не найден: {path}")
        return
    content = read_file(path)
    orig = content

    dead_block = re.compile(
        r'\t\{\r?\n'
        r'\t\tSDLKey baseKeys\[\] = \{\r?\n'
        r'\t\t\tOptions::keyBaseSelect1, Options::keyBaseSelect2, Options::keyBaseSelect3, Options::keyBaseSelect4,\r?\n'
        r'\t\t\tOptions::keyBaseSelect5, Options::keyBaseSelect6, Options::keyBaseSelect7, Options::keyBaseSelect8\r?\n'
        r'\t\t\};\r?\n'
        r'\t\tfor \(int i = 0; i < 8; \+\+i\)\r?\n'
        r'\t\t\{\r?\n'
        r'\t\t\t_btnGeoscape->onKeyboardPress\(\(ActionHandler\)&BasescapeState::handleKeyPress, \(SDLKey\)\(SDLK_1 \+ i\)\);\r?\n'
        r'\t\t\tif \(baseKeys\[i\] != SDLK_UNKNOWN\)\r?\n'
        r'\t\t\t\{\r?\n'
        r'\t\t\t\t_btnGeoscape->onKeyboardPress\(\(ActionHandler\)&BasescapeState::handleKeyPress, baseKeys\[i\]\);\r?\n'
        r'\t\t\t\}\r?\n'
        r'\t\t\}\r?\n'
        r'\t\}'
    )
    if dead_block.search(content):
        content = dead_block.sub('\t_mini->onKeyboardPress((ActionHandler)&BasescapeState::handleKeyPress);', content, count=1)
        print(f"[OK] {path}: удалён дублирующий биндинг клавиш на _btnGeoscape")

    if content != orig:
        write_file(path, content)

def patch_inventory():
    path = os.path.join("src", "Battlescape", "Inventory.cpp")
    if not os.path.exists(path):
        print(f"[SKIP] Не найден: {path}")
        return
    content = read_file(path)
    orig = content

    # 1. Проверка prevS->getType() == INV_SLOT при возврате предмета из руки
    old_prev_check = (
        'if (item->getRules()->canBePlacedIntoInventorySection(prevS) &&\n'
        '\t\t\t\t\t\t\t\t\t!overlapItems(_selUnit, item, prevS, px, py) &&\n'
        '\t\t\t\t\t\t\t\t\tprevS->fitItemInSlot(item->getRules(), px, py))'
    )
    new_prev_check = (
        'if (prevS->getType() == INV_SLOT &&\n'
        '\t\t\t\t\t\t\t\t\titem->getRules()->canBePlacedIntoInventorySection(prevS) &&\n'
        '\t\t\t\t\t\t\t\t\t!overlapItems(_selUnit, item, prevS, px, py) &&\n'
        '\t\t\t\t\t\t\t\t\tprevS->fitItemInSlot(item->getRules(), px, py))'
    )
    for sep in ('\r\n', '\n'):
        op = old_prev_check.replace('\n', sep)
        np = new_prev_check.replace('\n', sep)
        if op in content:
            content = content.replace(op, np, 1)
            print(f"[OK] {path}: добавлена проверка prevS->getType() == INV_SLOT")

    # 2. Учёт r->isBlockingBothHands() в getSelfUseCost (без изменения поведения useOnSelf)
    old_hand_check = (
        '\t\tbool freeR = _inventorySlotRightHand && r->canBePlacedIntoInventorySection(_inventorySlotRightHand)\n'
        '\t\t\t&& !overlapItems(_selUnit, _selItem, _inventorySlotRightHand)\n'
        '\t\t\t&& (!lw || !lw->getRules()->isBlockingBothHands());\n'
        '\t\tbool freeL = _inventorySlotLeftHand && r->canBePlacedIntoInventorySection(_inventorySlotLeftHand)\n'
        '\t\t\t&& !overlapItems(_selUnit, _selItem, _inventorySlotLeftHand)\n'
        '\t\t\t&& (!rw || !rw->getRules()->isBlockingBothHands());'
    )
    new_hand_check = (
        '\t\tbool freeR = _inventorySlotRightHand && r->canBePlacedIntoInventorySection(_inventorySlotRightHand)\n'
        '\t\t\t&& !overlapItems(_selUnit, _selItem, _inventorySlotRightHand)\n'
        '\t\t\t&& (!lw || (!lw->getRules()->isBlockingBothHands() && !r->isBlockingBothHands()));\n'
        '\t\tbool freeL = _inventorySlotLeftHand && r->canBePlacedIntoInventorySection(_inventorySlotLeftHand)\n'
        '\t\t\t&& !overlapItems(_selUnit, _selItem, _inventorySlotLeftHand)\n'
        '\t\t\t&& (!rw || (!rw->getRules()->isBlockingBothHands() && !r->isBlockingBothHands()));'
    )
    for sep in ('\r\n', '\n'):
        oh = old_hand_check.replace('\n', sep)
        nh = new_hand_check.replace('\n', sep)
        if oh in content:
            content = content.replace(oh, nh, 1)
            print(f"[OK] {path}: уточнена проверка isBlockingBothHands() в getSelfUseCost()")

    if content != orig:
        write_file(path, content)

def main():
    if not os.path.isdir("src"):
        print("Ошибка: запустите скрипт из корневой папки репозитория (где находится папка src/).")
        sys.exit(1)

    patch_purchase_state()
    patch_sell_state()
    patch_saved_game()
    patch_basescape_state()
    patch_inventory()
    print("\nГотово! Проверьте результат: git diff")

if __name__ == "__main__":
    main()
