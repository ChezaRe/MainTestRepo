import os
import re

def find_header(header_name, default_rel):
    for root, _, files in os.walk("src"):
        if header_name in files:
            rel_path = os.path.relpath(os.path.join(root, header_name), os.path.join("src", "Basescape"))
            return f'#include "{rel_path.replace(os.sep, "/")}"'
    return default_rel

def patch_purchase_state():
    filepath = os.path.join("src", "Basescape", "PurchaseState.cpp")
    if not os.path.exists(filepath):
        print(f"Ошибка: файл {filepath} не найден.")
        return

    with open(filepath, "rb") as f:
        raw_data = f.read()

    newline = "\r\n" if b"\r\n" in raw_data else "\n"
    content = raw_data.decode("utf-8").replace("\r\n", "\n")

    inc_trtv = find_header("TransformationTreeViewerState.h", '#include "../Ufopaedia/TransformationTreeViewerState.h"')
    inc_ttv = find_header("TechTreeViewerState.h", '#include "../Ufopaedia/TechTreeViewerState.h"')

    # 1. Добавляем необходимые #include
    target_inc = '#include "../Ufopaedia/Ufopaedia.h"'
    if target_inc in content:
        additions = []
        if "TransformationTreeViewerState.h" not in content:
            additions.append(inc_trtv)
        if "TechTreeViewerState.h" not in content:
            additions.append(inc_ttv)
        if additions:
            content = content.replace(target_inc, target_inc + "\n" + "\n".join(additions), 1)
            for a in additions:
                print(f"Добавлен заголовок: {a}")

    # 2. Заменяем весь блок isMiddleClick в lstItemsMousePress
    pattern = re.compile(
        r'\telse if \(_game->isMiddleClick\(action, true\)\)\n\t\{\n.*?\n\t\}\n(?=\telse if \(_game->isRightClick\(action, true\)\))',
        re.DOTALL
    )

    new_middle_block = (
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
        '\t\telse if (getRow().type == TRANSFER_ITEM)\n'
        '\t\t{\n'
        '\t\t\tRuleItem *rule = (RuleItem*)getRow().rule;\n'
        '\t\t\tif (rule != 0)\n'
        '\t\t\t{\n'
        '\t\t\t\tif (_game->isCtrlPressed(true))\n'
        '\t\t\t\t{\n'
        '\t\t\t\t\tauto *ttv = new TechTreeViewerState();\n'
        '\t\t\t\t\tttv->setSelectedTopic(rule->getType(), TTV_ITEMS, true);\n'
        '\t\t\t\t\t_game->pushState(ttv);\n'
        '\t\t\t\t}\n'
        '\t\t\t\telse\n'
        '\t\t\t\t{\n'
        '\t\t\t\t\tstd::string articleId = rule->getUfopediaType();\n'
        '\t\t\t\t\tUfopaedia::openArticle(_game, articleId);\n'
        '\t\t\t\t}\n'
        '\t\t\t}\n'
        '\t\t}\n'
        '\t\telse if (getRow().type == TRANSFER_CRAFT)\n'
        '\t\t{\n'
        '\t\t\tRuleCraft *rule = (RuleCraft*)getRow().rule;\n'
        '\t\t\tif (rule != 0)\n'
        '\t\t\t{\n'
        '\t\t\t\tif (_game->isCtrlPressed(true))\n'
        '\t\t\t\t{\n'
        '\t\t\t\t\tauto *ttv = new TechTreeViewerState();\n'
        '\t\t\t\t\tttv->setSelectedTopic(rule->getType(), TTV_CRAFTS, true);\n'
        '\t\t\t\t\t_game->pushState(ttv);\n'
        '\t\t\t\t}\n'
        '\t\t\t\telse\n'
        '\t\t\t\t{\n'
        '\t\t\t\t\tstd::string articleId = rule->getType();\n'
        '\t\t\t\t\tUfopaedia::openArticle(_game, articleId);\n'
        '\t\t\t\t}\n'
        '\t\t\t}\n'
        '\t\t}\n'
        '\t}\n'
    )

    if pattern.search(content):
        content = pattern.sub(new_middle_block, content, count=1)
        print("Блок isMiddleClick успешно обновлен (использован TTV_CRAFTS).")
    else:
        print("Ошибка: не удалось найти блок isMiddleClick в PurchaseState.cpp.")
        return

    out_data = content.replace("\n", newline).encode("utf-8")
    with open(filepath, "wb") as f:
        f.write(out_data)
    print(f"Файл {filepath} успешно сохранен.")

if __name__ == "__main__":
    patch_purchase_state()
