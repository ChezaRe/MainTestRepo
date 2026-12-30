import os

def patch_file(filepath, target, replacement, desc):
    if not os.path.exists(filepath):
        print(f"[SKIP] Файл не найден: {filepath}")
        return False

    with open(filepath, "r", encoding="utf-8-sig") as f:
        content = f.read()

    newline = "\r\n" if "\r\n" in content else "\n"
    normalized = content.replace("\r\n", "\n")

    if replacement in normalized:
        print(f"[INFO] {filepath}: уже применено ({desc})")
        return False
    elif target in normalized:
        normalized = normalized.replace(target, replacement, 1)
        with open(filepath, "w", encoding="utf-8", newline="") as f:
            f.write(normalized.replace("\n", newline))
        print(f"[OK] {filepath}: {desc}")
        return True
    else:
        print(f"[WARN] {filepath}: не найден фрагмент для '{desc}'")
        return False

def main():
    purchase_path = os.path.join("src", "Basescape", "PurchaseState.cpp")
    patch_file(
        purchase_path,
        "_lstItems->setSelectable(true);\n\t_lstItems->setBackground(_window);\n\t_lstItems->setMargin(2);",
        "_lstItems->setSelectable(true);\n\t_lstItems->setBackground(_window);\n\t_lstItems->setMargin(2);\n\t_lstItems->setWordWrap(true);",
        "Включение переноса строк (setWordWrap) в окне покупки"
    )

    sell_path = os.path.join("src", "Basescape", "SellState.cpp")
    patch_file(
        sell_path,
        "_lstItems->setSelectable(true);\n\t_lstItems->setBackground(_window);\n\t_lstItems->setMargin(2);",
        "_lstItems->setSelectable(true);\n\t_lstItems->setBackground(_window);\n\t_lstItems->setMargin(2);\n\t_lstItems->setWordWrap(true);",
        "Включение переноса строк (setWordWrap) в окне продажи"
    )

    print("\nГотово! Можно пересобирать проект.")

if __name__ == "__main__":
    main()
