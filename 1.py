from pathlib import Path

def find_file(name: str) -> Path:
    for base in [Path.cwd(), Path(__file__).resolve().parent, Path(r"C:\MainTestRepo"), Path.home() / "Desktop"]:
        if not base.exists():
            continue
        for p in base.rglob("*"):
            if p.is_file() and p.name.lower() == name.lower():
                return p
    raise FileNotFoundError(f"Файл {name} не найден")

INV_CPP = find_file("InventoryState.cpp")
raw = INV_CPP.read_bytes()
eol = "\r\n" if b"\r\n" in raw else "\n"
txt = raw.decode("utf-8").replace("\r\n", "\n")

MODAL_CODE = """class SoldierAllStatCapsState : public State
{
private:
\tWindow *_window;
\tText *_txtTitle, *_txtClass, *_txtStat, *_txtProgress;
\tstd::vector<Text*> _txtStatNames, _txtStatValues;
\tstd::vector<bool> _isMaxed;
\tTextButton *_btnOk;
\tconst Soldier *_soldier;
public:
\tSoldierAllStatCapsState(const Soldier *soldier) : _soldier(soldier)
\t{
\t\t_screen = false;

\t\tconst UnitStats *baseStats = _soldier->getCurrentStats();
\t\tconst UnitStats sCaps = _soldier->getRules()->getStatCaps();

\t\tstruct StatRow { const char *lbl; UnitStats::Ptr ptr; bool show; };
\t\tbool showMana = _game->getMod()->isManaFeatureEnabled() && _game->getSavedGame()->isManaUnlocked(_game->getMod());
\t\tbool showPsiStr = (baseStats->psiSkill > 0 || (Options::psiStrengthEval && _game->getSavedGame()->isResearched(_game->getMod()->getPsiRequirements())));
\t\tbool showPsiSkill = (baseStats->psiSkill > 0 || sCaps.psiSkill > 0);

\t\tStatRow allRows[] = {
\t\t\t{ "STR_TIME_UNITS",        &UnitStats::tu,          true },
\t\t\t{ "STR_STAMINA",           &UnitStats::stamina,     true },
\t\t\t{ "STR_HEALTH",            &UnitStats::health,      true },
\t\t\t{ "STR_BRAVERY",         &UnitStats::bravery,     true },
\t\t\t{ "STR_REACTIONS",         &UnitStats::reactions,   true },
\t\t\t{ "STR_FIRING_ACCURACY",   &UnitStats::firing,      true },
\t\t\t{ "STR_THROWING_ACCURACY", &UnitStats::throwing,    true },
\t\t\t{ "STR_MELEE_ACCURACY",    &UnitStats::melee,       true },
\t\t\t{ "STR_STRENGTH",          &UnitStats::strength,    true },
\t\t\t{ "STR_MANA_POOL",         &UnitStats::mana,        showMana },
\t\t\t{ "STR_PSIONIC_STRENGTH", &UnitStats::psiStrength, showPsiStr },
\t\t\t{ "STR_PSIONIC_SKILL",    &UnitStats::psiSkill,    showPsiSkill },
\t\t};

\t\tstd::vector<StatRow> rows;
\t\tfor (const auto &r : allRows)
\t\t{
\t\t\tif (r.show) rows.push_back(r);
\t\t}

\t\tint count = (int)rows.size();
\t\tint winH = 78 + count * 10;
\t\tint winY = (200 - winH) / 2;

\t\t_window = new Window(this, 224, winH, 48, winY, POPUP_BOTH);
\t\t_txtTitle = new Text(208, 17, 56, winY + 6);
\t\t_txtClass = new Text(208, 9, 56, winY + 23);
\t\t_txtStat = new Text(130, 9, 60, winY + 35);
\t\t_txtProgress = new Text(64, 9, 180, winY + 35);
\t\t_btnOk = new TextButton(120, 16, 100, winY + winH - 22);

\t\tsetInterface("allocateMartial");
\t\tadd(_window, "window", "allocateMartial");
\t\tadd(_txtTitle, "text", "allocateMartial");
\t\tadd(_txtClass, "text", "allocateMartial");
\t\tadd(_txtStat, "text", "allocateMartial");
\t\tadd(_txtProgress, "text", "allocateMartial");
\t\tadd(_btnOk, "button", "allocateMartial");

\t\tfor (int i = 0; i < count; ++i)
\t\t{
\t\t\tint y = winY + 47 + i * 10;
\t\t\tText *tName = new Text(130, 9, 60, y);
\t\t\tText *tVal = new Text(64, 9, 180, y);
\t\t\tadd(tName, "list", "allocateMartial");
\t\t\tadd(tVal, "list", "allocateMartial");
\t\t\t_txtStatNames.push_back(tName);
\t\t\t_txtStatValues.push_back(tVal);

\t\t\tconst int cur = baseStats->*(rows[i].ptr);
\t\t\tconst int cap = sCaps.*(rows[i].ptr);
\t\t\t_isMaxed.push_back(cur >= cap);

\t\t\tstd::ostringstream valSs;
\t\t\tvalSs << cur << " / " << cap;
\t\t\ttName->setText(tr(rows[i].lbl));
\t\t\ttVal->setAlign(ALIGN_RIGHT);
\t\t\ttVal->setText(valSs.str());
\t\t}

\t\tcenterAllSurfaces();

\t\tsetWindowBackground(_window, "allocateMartial");
\t\t_txtTitle->setBig();
\t\t_txtTitle->setAlign(ALIGN_CENTER);
\t\t_txtTitle->setText(_soldier->getName(false, 24));

\t\t_txtClass->setAlign(ALIGN_CENTER);
\t\t_txtClass->setText(tr(_soldier->getRules()->getType()));

\t\t_txtStat->setText(tr("STR_STATISTIC"));
\t\t_txtProgress->setAlign(ALIGN_RIGHT);
\t\t_txtProgress->setText(tr("STR_TRAINING_CAPS_HEADER"));

\t\t_btnOk->setText(tr("STR_OK"));
\t\t_btnOk->onMouseClick((ActionHandler)&SoldierAllStatCapsState::btnOkClick);
\t\t_btnOk->onKeyboardPress((ActionHandler)&SoldierAllStatCapsState::btnOkClick, Options::keyCancel);
\t\t_btnOk->onKeyboardPress((ActionHandler)&SoldierAllStatCapsState::btnOkClick, Options::keyOk);
\t}
\tvoid init() override
\t{
\t\tState::init();
\t\t_txtClass->setColor(213);

\t\tbool allMaxed = true;
\t\tfor (bool m : _isMaxed)
\t\t{
\t\t\tif (!m) { allMaxed = false; break; }
\t\t}

\t\tfor (size_t i = 0; i < _txtStatNames.size(); ++i)
\t\t{
\t\t\tconst Uint8 col = allMaxed ? 246 : (_isMaxed[i] ? 241 : 213);
\t\t\t_txtStatNames[i]->setColor(col);
\t\t\t_txtStatValues[i]->setColor(col);
\t\t}
\t}
\t~SoldierAllStatCapsState() override {}
\tvoid btnOkClick(Action *)
\t{
\t\t_game->popState();
\t}
};

"""

if "class SoldierAllStatCapsState" not in txt:
    txt = txt.replace(
        '#include "../Interface/Text.h"',
        '#include "../Interface/Text.h"\n#include "../Interface/Window.h"',
        1,
    )
    txt = txt.replace(
        "InventoryState::InventoryState(bool tu, BattlescapeState *parent, Base *base, bool noCraft) :",
        MODAL_CODE + "InventoryState::InventoryState(bool tu, BattlescapeState *parent, Base *base, bool noCraft) :",
        1,
    )
    txt = txt.replace(
        '_btnRank->onMouseClick((ActionHandler)&InventoryState::btnRankClick);',
        '_btnRank->onMouseClick((ActionHandler)&InventoryState::btnRankClick);\n\t_btnRank->onMouseClick((ActionHandler)&InventoryState::btnRankClick, SDL_BUTTON_MIDDLE);',
        1,
    )

    old_rank_fn = """void InventoryState::btnRankClick(Action *)
{
\t// don't accept clicks when moving items
\tif (_inv->getSelectedItem() != 0)
\t{
\t\treturn;
\t}

\t_game->pushState(new UnitInfoState(_battleGame->getSelectedUnit(), _parent, true, false));
}"""

    new_rank_fn = """void InventoryState::btnRankClick(Action *action)
{
\t// don't accept clicks when moving items
\tif (_inv->getSelectedItem() != 0)
\t{
\t\treturn;
\t}

\tBattleUnit *unit = _battleGame->getSelectedUnit();
\tif (action->getDetails()->button.button == SDL_BUTTON_MIDDLE)
\t{
\t\tif (unit && unit->getGeoscapeSoldier() && _game->isCtrlPressed())
\t\t{
\t\t\t_game->pushState(new SoldierAllStatCapsState(unit->getGeoscapeSoldier()));
\t\t}
\t\treturn;
\t}

\t_game->pushState(new UnitInfoState(unit, _parent, true, false));
}"""

    txt = txt.replace(old_rank_fn, new_rank_fn, 1)

    # Восстанавливаем PAL_BATTLESCAPE при возврате из SoldierAllStatCapsState
    txt = txt.replace(
        "void InventoryState::init()\n{\n\tState::init();",
        'void InventoryState::init()\n{\n\tsetStandardPalette("PAL_BATTLESCAPE");\n\tState::init();',
        1,
    )

    INV_CPP.write_bytes(txt.replace("\n", eol).encode("utf-8"))
    print("[PATCHED]", INV_CPP)
