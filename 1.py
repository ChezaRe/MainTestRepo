import re
from pathlib import Path

def main():
    root = Path(__file__).resolve().parent
    for d in [root, root.parent, root.parent.parent]:
        h_path = d / "src/Basescape/TransferItemsState.h"
        cpp_path = d / "src/Basescape/TransferItemsState.cpp"
        if h_path.is_file() and cpp_path.is_file():
            break
    else:
        raise FileNotFoundError("Не найдены TransferItemsState.h / TransferItemsState.cpp")

    # 1. Чистим TransferItemsState.h
    h_text = h_path.read_text(encoding="utf-8")
    h_text = re.sub(r"\r?\n\tvoid keyBaseClick\(Action \*action\);", "", h_text)
    h_path.write_text(h_text, encoding="utf-8")

    # 2. Чистим TransferItemsState.cpp
    cpp_text = cpp_path.read_text(encoding="utf-8")
    nl = "\r\n" if "\r\n" in cpp_text else "\n"

    # Удаляем namespace с s_tCat, если остался
    cpp_text = re.sub(
        r"namespace\s*\{[^{}]*s_tCat[^{}]*\}\r?\n",
        "",
        cpp_text,
        flags=re.DOTALL
    )

    # Возвращаем стандартный заголовок
    cpp_text = re.sub(
        r'\t_txtTitle->setText\([^\n]*_baseFrom->getName\(\)[^\n]*\);',
        '\t_txtTitle->setText(tr("STR_TRANSFER"));',
        cpp_text
    )

    # Восстанавливаем блок от btnQuickSearchToggle до _timerInc = new Timer(250);
    cpp_text = re.sub(
        r'(\t_btnOk->onKeyboardRelease\(\(ActionHandler\)&TransferItemsState::btnQuickSearchToggle, Options::keyToggleQuickSearch\);).*?(\t_timerInc = new Timer\(250\);)',
        (
            r'\1' + nl + nl +
            '\tfor (const auto& row : _items)' + nl +
            '\t{' + nl +
            '\t\tif (row.type == TRANSFER_ITEM)' + nl +
            '\t\t{' + nl +
            '\t\t\tconst RuleItem *rule = (const RuleItem*)row.rule;' + nl +
            '\t\t\t_storageSnapshotFrom[rule] = _baseFrom->getStorageItems()->getItem(rule);' + nl +
            '\t\t\t_storageSnapshotTo[rule] = _baseTo->getStorageItems()->getItem(rule);' + nl +
            '\t\t}' + nl +
            '\t}' + nl + nl +
            '\tupdateList();' + nl + nl +
            r'\2'
        ),
        cpp_text,
        count=1,
        flags=re.DOTALL
    )

    # Удаляем метод TransferItemsState::keyBaseClick в конце файла, если остался
    cpp_text = re.sub(
        r"\r?\nvoid TransferItemsState::keyBaseClick\(Action \*action\).*?\n\}\r?\n",
        "\n",
        cpp_text,
        flags=re.DOTALL
    )

    cpp_path.write_text(cpp_text, encoding="utf-8")
    print("[OK] TransferItemsState.h и TransferItemsState.cpp полностью очищены и восстановлены")

if __name__ == "__main__":
    main()
