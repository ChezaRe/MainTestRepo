import os

def patch_tech_tree_viewer():
    filepath = os.path.join("src", "Basescape", "TechTreeViewerState.cpp")
    if not os.path.exists(filepath):
        print(f"Ошибка: файл {filepath} не найден.")
        return

    with open(filepath, "rb") as f:
        raw_data = f.read()

    newline = "\r\n" if b"\r\n" in raw_data else "\n"
    content = raw_data.decode("utf-8").replace("\r\n", "\n")

    old_block = (
        '\t\t// 5. person joining\n'
        '\t\tif (rule->getSpawnedPersonType() != "")\n'
        '\t\t{\n'
        '\t\t\t_lstRight->addRow(1, tr("STR_PERSON_RECRUITED").c_str());\n'
        '\t\t\t_lstRight->setRowColor(row, _blue);\n'
        '\t\t\t_rightTopics.push_back("-");\n'
        '\t\t\t_rightFlags.push_back(TTV_NONE);\n'
        '\t\t\t++row;\n'
        '\n'
        '\t\t\t// person joining\n'
        '\t\t\tstd::ostringstream name;\n'
        '\t\t\tname << "  ";\n'
        '\t\t\tif (rule->getSpawnedSoldierTemplate().yaml != "")\n'
        '\t\t\t{\n'
        '\t\t\t\tname << "*";\n'
        '\t\t\t}\n'
        '\t\t\tname << tr(rule->getSpawnedPersonName() != "" ? rule->getSpawnedPersonName() : rule->getSpawnedPersonType());\n'
        '\t\t\t_lstRight->addRow(1, name.str().c_str());\n'
        '\t\t\t_lstRight->setRowColor(row, _white);\n'
        '\t\t\t_rightTopics.push_back("-");\n'
        '\t\t\t_rightFlags.push_back(TTV_NONE);\n'
        '\t\t\t++row;\n'
        '\t\t}'
    )

    new_block = (
        '\t\t// 5. person joining\n'
        '\t\tif (rule->getSpawnedPersonType() != "")\n'
        '\t\t{\n'
        '\t\t\t_lstRight->addRow(1, tr("STR_PERSON_RECRUITED").c_str());\n'
        '\t\t\t_lstRight->setRowColor(row, _blue);\n'
        '\t\t\t_rightTopics.push_back("-");\n'
        '\t\t\t_rightFlags.push_back(TTV_NONE);\n'
        '\t\t\t++row;\n'
        '\n'
        '\t\t\t// person joining\n'
        '\t\t\tRuleSoldier *soldierRule = _game->getMod()->getSoldier(rule->getSpawnedPersonType(), false);\n'
        '\t\t\tstd::ostringstream name;\n'
        '\t\t\tname << "  ";\n'
        '\t\t\tif (soldierRule)\n'
        '\t\t\t{\n'
        '\t\t\t\tname << "[С] ";\n'
        '\t\t\t}\n'
        '\t\t\tif (rule->getSpawnedSoldierTemplate().yaml != "")\n'
        '\t\t\t{\n'
        '\t\t\t\tname << "*";\n'
        '\t\t\t}\n'
        '\t\t\tname << tr(rule->getSpawnedPersonName() != "" ? rule->getSpawnedPersonName() : rule->getSpawnedPersonType());\n'
        '\t\t\t_lstRight->addRow(1, name.str().c_str());\n'
        '\t\t\tif (soldierRule)\n'
        '\t\t\t{\n'
        '\t\t\t\t_lstRight->setRowColor(row, _cProdSol.c1);\n'
        '\t\t\t\t_rightTopics.push_back(rule->getSpawnedPersonType());\n'
        '\t\t\t\t_rightFlags.push_back(TTV_SOLDIER_TYPES);\n'
        '\t\t\t}\n'
        '\t\t\telse\n'
        '\t\t\t{\n'
        '\t\t\t\t_lstRight->setRowColor(row, _white);\n'
        '\t\t\t\t_rightTopics.push_back("-");\n'
        '\t\t\t\t_rightFlags.push_back(TTV_NONE);\n'
        '\t\t\t}\n'
        '\t\t\t++row;\n'
        '\t\t}'
    )

    if new_block in content:
        print("Патч уже применен в TechTreeViewerState.cpp.")
        return

    if old_block in content:
        content = content.replace(old_block, new_block, 1)
        out_data = content.replace("\n", newline).encode("utf-8")
        with open(filepath, "wb") as f:
            f.write(out_data)
        print(f"Файл {filepath} успешно обновлен.")
    else:
        print("Ошибка: не удалось найти блок STR_PERSON_RECRUITED в TechTreeViewerState.cpp.")

if __name__ == "__main__":
    patch_tech_tree_viewer()
