from pathlib import Path

def find_file(name: str) -> Path:
    for base in [Path.cwd(), Path(__file__).resolve().parent, Path(r"C:\MainTestRepo"), Path.home() / "Desktop"]:
        if not base.exists():
            continue
        for p in base.rglob("*"):
            if p.is_file() and p.name.lower() == name.lower():
                return p
    raise FileNotFoundError(f"Файл {name} не найден")

# 1. Патчим CraftSoldiersState.h
CS_H = find_file("CraftSoldiersState.h")
raw_h = CS_H.read_bytes()
eol_h = "\r\n" if b"\r\n" in raw_h else "\n"
txt_h = raw_h.decode("utf-8").replace("\r\n", "\n")

if "_btnShowClass" not in txt_h:
    txt_h = txt_h.replace(
        "class TextButton;",
        "class TextButton;\nclass ToggleTextButton;",
        1,
    )
    txt_h = txt_h.replace(
        "TextButton *_btnPreview;",
        "TextButton *_btnPreview;\n\tToggleTextButton *_btnShowClass;",
        1,
    )
    txt_h = txt_h.replace(
        "void btnPreviewClick(Action *action);",
        "void btnPreviewClick(Action *action);\n\t/// Handler for clicking the toggle class/rank button (*).\n\tvoid btnShowClassClick(Action *action);",
        1,
    )
    CS_H.write_bytes(txt_h.replace("\n", eol_h).encode("utf-8"))
    print("[PATCHED]", CS_H)

# 2. Патчим CraftSoldiersState.cpp
CS_CPP = CS_H.with_name("CraftSoldiersState.cpp")
raw_c = CS_CPP.read_bytes()
eol_c = "\r\n" if b"\r\n" in raw_c else "\n"
txt_c = raw_c.decode("utf-8").replace("\r\n", "\n")

if "_btnShowClass" not in txt_c:
    txt_c = txt_c.replace(
        '#include "../Interface/TextButton.h"',
        '#include "../Interface/TextButton.h"\n#include "../Interface/ToggleTextButton.h"\n#include "../Mod/RuleSoldier.h"',
        1,
    )

    old_btns = (
        "\t_btnOk = new TextButton(hidePreview ? 148 : 30, 16, hidePreview ? 164 : 274, 176);\n"
        "\t_btnPreview = new TextButton(102, 16, 164, 176);"
    )
    new_btns = (
        "\t_btnOk = new TextButton(hidePreview ? 126 : 32, 16, hidePreview ? 186 : 280, 176);\n"
        "\t_btnPreview = new TextButton(102, 16, 152, 176);\n"
        "\t_btnShowClass = new ToggleTextButton(18, 16, hidePreview ? 164 : 258, 176);"
    )
    txt_c = txt_c.replace(old_btns, new_btns, 1)

    txt_c = txt_c.replace(
        "_cbxSortBy = new ComboBox(this, 148, 16, 8, 176, true);",
        "_cbxSortBy = new ComboBox(this, hidePreview ? 148 : 140, 16, 8, 176, true);",
        1,
    )

    txt_c = txt_c.replace(
        'add(_btnPreview, "button", "craftSoldiers");',
        'add(_btnPreview, "button", "craftSoldiers");\n\tadd(_btnShowClass, "button", "craftSoldiers");',
        1,
    )

    txt_c = txt_c.replace(
        '_btnPreview->onMouseClick((ActionHandler)&CraftSoldiersState::btnPreviewClick);',
        '_btnPreview->onMouseClick((ActionHandler)&CraftSoldiersState::btnPreviewClick);\n\n'
        '\t_btnShowClass->setText("*");\n'
        '\t_btnShowClass->setPressed(false);\n'
        '\t_btnShowClass->onMouseClick((ActionHandler)&CraftSoldiersState::btnShowClassClick, 0);',
        1,
    )

    old_loop = (
        '\tCraft *c = _base->getCrafts()->at(_craft);\n'
        '\tBaseSumDailyRecovery recovery = _base->getSumRecoveryPerDay();\n'
        '\tfor (const auto* soldier : *_base->getSoldiers())\n'
        '\t{\n'
        '\t\tif (_dynGetter != NULL)\n'
        '\t\t{\n'
        '\t\t\t// call corresponding getter\n'
        '\t\t\tint dynStat = (*_dynGetter)(_game, soldier);\n'
        '\t\t\tstd::ostringstream ss;\n'
        '\t\t\tss << dynStat;\n'
        '\t\t\t_lstSoldiers->addRow(4, soldier->getName(true, 19).c_str(), tr(soldier->getRankString()).c_str(), soldier->getCraftString(_game->getLanguage(), recovery).c_str(), ss.str().c_str());\n'
        '\t\t}\n'
        '\t\telse\n'
        '\t\t{\n'
        '\t\t\t_lstSoldiers->addRow(3, soldier->getName(true, 19).c_str(), tr(soldier->getRankString()).c_str(), soldier->getCraftString(_game->getLanguage(), recovery).c_str());\n'
        '\t\t}'
    )

    new_loop = (
        '\tbool showClass = _btnShowClass->getPressed();\n'
        '\t_txtRank->setText(tr(showClass ? "STR_SOLDIER_TYPE" : "STR_RANK"));\n\n'
        '\tCraft *c = _base->getCrafts()->at(_craft);\n'
        '\tBaseSumDailyRecovery recovery = _base->getSumRecoveryPerDay();\n'
        '\tfor (const auto* soldier : *_base->getSoldiers())\n'
        '\t{\n'
        '\t\tstd::string rankOrClass = showClass ? tr(soldier->getRules()->getType()) : tr(soldier->getRankString());\n'
        '\t\tif (_dynGetter != NULL)\n'
        '\t\t{\n'
        '\t\t\t// call corresponding getter\n'
        '\t\t\tint dynStat = (*_dynGetter)(_game, soldier);\n'
        '\t\t\tstd::ostringstream ss;\n'
        '\t\t\tss << dynStat;\n'
        '\t\t\t_lstSoldiers->addRow(4, soldier->getName(true, 19).c_str(), rankOrClass.c_str(), soldier->getCraftString(_game->getLanguage(), recovery).c_str(), ss.str().c_str());\n'
        '\t\t}\n'
        '\t\telse\n'
        '\t\t{\n'
        '\t\t\t_lstSoldiers->addRow(3, soldier->getName(true, 19).c_str(), rankOrClass.c_str(), soldier->getCraftString(_game->getLanguage(), recovery).c_str());\n'
        '\t\t}'
    )

    txt_c = txt_c.replace(old_loop, new_loop, 1)

    txt_c = txt_c.replace(
        "void CraftSoldiersState::btnAIClick(Action *action)\n{\n\tCraft *c = _base->getCrafts()->at(_craft);\n\t_game->pushState(new SoldiersAIState(c));\n\n}",
        "void CraftSoldiersState::btnAIClick(Action *action)\n{\n\tCraft *c = _base->getCrafts()->at(_craft);\n\t_game->pushState(new SoldiersAIState(c));\n}\n\nvoid CraftSoldiersState::btnShowClassClick(Action *)\n{\n\tinitList(_lstSoldiers->getScroll());\n}",
        1,
    )

    CS_CPP.write_bytes(txt_c.replace("\n", eol_c).encode("utf-8"))
    print("[PATCHED]", CS_CPP)
