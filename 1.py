import os

file_path = os.path.join("src", "Savegame", "BattleItem.cpp")

if not os.path.exists(file_path):
    print(f"Ошибка: файл {file_path} не найден. Запустите скрипт из корня репозитория.")
    exit(1)

with open(file_path, "r", encoding="utf-8", newline="") as f:
    content = f.read()

old_line = "\tif (_ammoQuantity || _rules->isAmmoRechargeable()) // To consider: maybe it would be better to just always write also zero?"
new_line = "\tif (_rules->getClipSize() > 0)"

if new_line in content and old_line not in content:
    print("Патч уже был применён ранее.")
elif old_line in content:
    updated_content = content.replace(old_line, new_line, 1)
    with open(file_path, "w", encoding="utf-8", newline="") as f:
        f.write(updated_content)
    print(f"Успешно: патч 41a4af6 применён к {file_path}.")
else:
    print("Ошибка: целевая строка не найдена. Возможно, файл был изменён.")
