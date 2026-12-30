import os
import sys

def patch_file(filepath, replacements):
    if not os.path.exists(filepath):
        print(f"[SKIP] Файл не найден: {filepath}")
        return False

    with open(filepath, "r", encoding="utf-8-sig") as f:
        content = f.read()

    # Сохраняем исходный стиль переносов строк (\r\n или \n)
    newline = "\r\n" if "\r\n" in content else "\n"
    normalized = content.replace("\r\n", "\n")

    changed = False
    for old_str, new_str, desc in replacements:
        if old_str in normalized:
            normalized = normalized.replace(old_str, new_str, 1)
            print(f"[OK] {filepath}: {desc}")
            changed = True
        elif new_str in normalized:
            print(f"[INFO] {filepath}: уже применено ({desc})")
        else:
            print(f"[WARN] {filepath}: не найден фрагмент для '{desc}'")

    if changed:
        with open(filepath, "w", encoding="utf-8", newline="") as f:
            f.write(normalized.replace("\n", newline))
    return changed

def main():
    purchase_path = os.path.join("src", "Basescape", "PurchaseState.cpp")
    purchase_patches = [
        (
            "_txtCost = new Text(102, 9, 152, 44);",
            "_txtCost = new Text(90, 9, 156, 44);",
            "Сдвиг заголовка цены (_txtCost)"
        ),
        (
            "//\t_lstItems->setColumns(4, 150, 55, 50, 32);\n\t_lstItems->setColumns(4, 140, 40, 40, 50, 17);",
            "_lstItems->setColumns(4, 134, 54, 34, 50);",
            "Расширение колонки цены до 54px и выравнивание столбцов"
        ),
    ]

    sell_path = os.path.join("src", "Basescape", "SellState.cpp")
    sell_patches = [
        (
            "_txtValue = new Text(40, 9, 270, 44);",
            "_txtValue = new Text(44, 9, 266, 44);",
            "Сдвиг заголовка стоимости (_txtValue)"
        ),
        (
            "//\t_lstItems->setColumns(4, 156, 54, 24, 53);\n\t_lstItems->setColumns(4, 147, 25, 60, 50, 5);",
            "_lstItems->setColumns(4, 143, 25, 60, 54);",
            "Расширение колонки стоимости в продаже до 54px"
        ),
    ]

    patch_file(purchase_path, purchase_patches)
    patch_file(sell_path, sell_patches)
    print("\nГотово! Можно пересобирать проект.")

if __name__ == "__main__":
    main()
