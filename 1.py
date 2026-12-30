import os
import re

def patch_purchase_state():
    filepath = os.path.join("src", "Basescape", "PurchaseState.cpp")
    if not os.path.exists(filepath):
        print(f"Ошибка: файл {filepath} не найден.")
        return

    with open(filepath, "rb") as f:
        raw_data = f.read()

    # Определяем стиль перевода строк (CRLF или LF)
    newline = "\r\n" if b"\r\n" in raw_data else "\n"
    content = raw_data.decode("utf-8").replace("\r\n", "\n")

    # Проверяем, где находится TransformationTreeViewerState.h
    if os.path.exists(os.path.join("src", "Ufopaedia", "TransformationTreeViewerState.h")):
        inc_line = '#include "../Ufopaedia/TransformationTreeViewerState.h"'
    elif os.path.exists(os.path.join("src", "Basescape", "TransformationTreeViewerState.h")):
        inc_line = '#include "TransformationTreeViewerState.h"'
    else:
        inc_line = '#include "../Ufopaedia/TransformationTreeViewerState.h"'

    # 1. Добавляем #include, если его еще нет
    if "TransformationTreeViewerState.h" not in content:
        target_inc = '#include "../Ufopaedia/Ufopaedia.h"'
        if target_inc in content:
            content = content.replace(target_inc, f"{target_inc}\n{inc_line}", 1)
            print(f"Добавлен заголовок: {inc_line}")
        else:
            print("Предупреждение: не найден якорь #include \"../Ufopaedia/Ufopaedia.h\"")

    # 2. Патчим блок isMiddleClick в lstItemsMousePress
    if "new TransformationTreeViewerState(rule)" in content:
        print("Патч для TransformationTreeViewerState уже применен в PurchaseState.cpp.")
    else:
        old_block = (
            '\telse if (_game->isMiddleClick(action, true))\n'
            '\t{\n'
            '\t\tif (getRow().type == TRANSFER_ITEM)'
        )

        new_block = (
            '\telse if (_game->isMiddleClick(action, true))\n'
            '\t{\n'
            '\t\tif (getRow().type == TRANSFER_SOLDIER)\n'
            '\t\t{\n'
            '\t\t\tRuleSoldier *rule = (RuleSoldier*)getRow().rule;\n'
            '\t\t\tif (rule != 0)\n'
            '\t\t\t{\n'
            '\t\t\t\tif (_game->isCtrlPressed(true))\n'
            '\t\t\t\t{\n'
            '\t\t\t\t\t_game->pushState(new TransformationTreeViewerState(rule));\n'
            '\t\t\t\t}\n'
            '\t\t\t\telse\n'
            '\t\t\t\t{\n'
            '\t\t\t\t\tstd::string articleId = rule->getType();\n'
            '\t\t\t\t\tUfopaedia::openArticle(_game, articleId);\n'
            '\t\t\t\t}\n'
            '\t\t\t}\n'
            '\t\t}\n'
            '\t\telse if (getRow().type == TRANSFER_ITEM)'
        )

        if old_block in content:
            content = content.replace(old_block, new_block, 1)
            print("Обработчик Ctrl + СКМ и СКМ для TRANSFER_SOLDIER успешно добавлен.")
        else:
            print("Ошибка: не удалось найти целевой блок isMiddleClick в PurchaseState.cpp.")
            return

    # Восстанавливаем исходные окончания строк и сохраняем
    out_data = content.replace("\n", newline).encode("utf-8")
    with open(filepath, "wb") as f:
        f.write(out_data)
    print(f"Файл {filepath} успешно обновлен.")

if __name__ == "__main__":
    patch_purchase_state()
