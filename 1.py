import re
from pathlib import Path

BASE = Path(__file__).resolve().parent
ROOT = next(p.parents[2] for p in BASE.rglob("AllocateTrainingState.cpp") if p.parts[-3:-1] == ("src", "Basescape"))
print("[ROOT]", ROOT)

def wr(rel, s):
    p = ROOT / rel
    p.write_text(s, encoding="utf-8", newline="\n")
    print("[OK]", rel)

def ed(rel, fn):
    p = ROOT / rel
    if not p.exists(): return
    raw = p.read_bytes()
    eol = "\r\n" if b"\r\n" in raw else "\n"
    t = raw.decode("utf-8")
    nt = fn(t)
    if nt != t:
        p.write_bytes(nt.replace("\r\n", "\n").replace("\n", eol).encode("utf-8"))
        print("[PATCHED]", rel)

wr("src/Basescape/TrainingStatCapsState.h", """#pragma once
#include "../Engine/State.h"
namespace OpenXcom {
class Window; class Text; class TextButton; class TextList; class Soldier;
class TrainingStatCapsState : public State {
\tWindow *_window; Text *_txtTitle, *_txtStat, *_txtProgress; TextList *_lstStats; TextButton *_btnOk;
\tconst Soldier *_soldier; bool _includeBonuses;
public:
\tTrainingStatCapsState(const Soldier *soldier, bool includeBonuses = false);
\t~TrainingStatCapsState();
\tvoid btnOkClick(Action *action);
};
}
""")

wr("src/Basescape/TrainingStatCapsState.cpp", """#include <sstream>
#include <algorithm>
#include "TrainingStatCapsState.h"
#include "../Engine/Game.h"
#include "../Engine/Language.h"
#include "../Engine/Options.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextButton.h"
#include "../Interface/TextList.h"
#include "../Savegame/Soldier.h"
#include "../Mod/RuleSoldier.h"
#include "../Mod/Unit.h"
namespace OpenXcom {
TrainingStatCapsState::TrainingStatCapsState(const Soldier *s, bool inc) : _soldier(s), _includeBonuses(inc) {
\t_screen = false;
\t_window = new Window(this, 224, 152, 48, 24, POPUP_BOTH);
\t_txtTitle = new Text(208, 17, 56, 32);
\t_txtStat = new Text(130, 9, 60, 52);
\t_txtProgress = new Text(74, 9, 190, 52);
\t_lstStats = new TextList(200, 72, 60, 64);
\t_btnOk = new TextButton(120, 16, 100, 152);
\tsetInterface("allocateMartial");
\tadd(_window, "window", "allocateMartial"); add(_txtTitle, "text", "allocateMartial");
\tadd(_txtStat, "text", "allocateMartial"); add(_txtProgress, "text", "allocateMartial");
\tadd(_lstStats, "list", "allocateMartial"); add(_btnOk, "button", "allocateMartial");
\tcenterAllSurfaces();
\tsetWindowBackground(_window, "allocateMartial");
\t_txtTitle->setBig(); _txtTitle->setAlign(ALIGN_CENTER); _txtTitle->setText(_soldier->getName(false, 24));
\t_txtStat->setText(tr("STR_STATISTIC"));
\t_txtProgress->setAlign(ALIGN_RIGHT); _txtProgress->setText(tr("STR_TRAINING_CAPS_HEADER"));
\t_lstStats->setColumns(2, 130, 70); _lstStats->setAlign(ALIGN_RIGHT, 1);
\t_lstStats->setBackground(_window); _lstStats->setMargin(2);
\t_btnOk->setText(tr("STR_OK"));
\t_btnOk->onMouseClick((ActionHandler)&TrainingStatCapsState::btnOkClick);
\t_btnOk->onKeyboardPress((ActionHandler)&TrainingStatCapsState::btnOkClick, Options::keyCancel);
\t_btnOk->onKeyboardPress((ActionHandler)&TrainingStatCapsState::btnOkClick, Options::keyOk);
\tconst UnitStats *b = _soldier->getCurrentStats();
\tconst UnitStats *v = _includeBonuses ? _soldier->getStatsWithSoldierBonusesOnly() : b;
\tconst UnitStats tc = _soldier->getRules()->getTrainingStatCaps(), sc = _soldier->getRules()->getStatCaps();
\tstruct R { const char *l; UnitStats::Ptr p; } rows[] = {
\t\t{"STR_TIME_UNITS",&UnitStats::tu},{"STR_STAMINA",&UnitStats::stamina},
\t\t{"STR_HEALTH",&UnitStats::health},{"STR_REACTIONS",&UnitStats::reactions},
\t\t{"STR_FIRING_ACCURACY",&UnitStats::firing},{"STR_THROWING_ACCURACY",&UnitStats::throwing},
\t\t{"STR_MELEE_ACCURACY",&UnitStats::melee},{"STR_STRENGTH",&UnitStats::strength}
\t};
\tint i = 0;
\tfor (const auto &r : rows) {
\t\tint cap = std::min(tc.*(r.p), sc.*(r.p));
\t\tstd::ostringstream ss; ss << (v->*(r.p)) << " / " << cap;
\t\t_lstStats->addRow(2, tr(r.l).c_str(), ss.str().c_str());
\t\t_lstStats->setRowColor(i++, (b->*(r.p) >= cap) ? 241 : _lstStats->getColor());
\t}
}
TrainingStatCapsState::~TrainingStatCapsState() {}
void TrainingStatCapsState::btnOkClick(Action *) { _game->popState(); }
}
""")

def p_alloc(t):
    if '#include "TrainingStatCapsState.h"' not in t:
        t = t.replace('#include "AllocateTrainingState.h"', '#include "AllocateTrainingState.h"\n#include "TrainingStatCapsState.h"', 1)
    rb = '_lstSoldiers->onMouseClick((ActionHandler)&AllocateTrainingState::lstSoldiersClick, SDL_BUTTON_RIGHT);'
    if "SDL_BUTTON_MIDDLE" not in t:
        t = t.replace(rb, rb + '\n\t_lstSoldiers->onMouseClick((ActionHandler)&AllocateTrainingState::lstSoldiersClick, SDL_BUTTON_MIDDLE);', 1)
    t = t.replace("\t\tif (isTraining)\n\t\t{\n\t\t\tColourTrainingStats(row);\n\t\t}\n\t\telse\n\t\t{\n\t\t\t_lstSoldiers->setRowColor(row, _lstSoldiers->getColor());\n\t\t}", "\t\tColourTrainingStats(row);", 1)
    t = re.sub(r"void AllocateTrainingState::ColourTrainingStats\(size_t row\)\s*\{.*?\n\}", """void AllocateTrainingState::ColourTrainingStats(size_t row)
{
\tconst Soldier* s = _base->getSoldiers()->at(row);
\tconst Uint8 bc = s->isInTraining() ? _lstSoldiers->getSecondaryColor() : _lstSoldiers->getColor();
\t_lstSoldiers->setRowColor(row, bc);
\tif (!Options::oxceTrainingHighlightMaxed) return;
\tconst UnitStats* bs = s->getCurrentStats();
\tconst UnitStats tc = s->getRules()->getTrainingStatCaps(), sc = s->getRules()->getStatCaps();
\tconst UnitStats::Ptr st[] = {&UnitStats::tu,&UnitStats::stamina,&UnitStats::health,&UnitStats::reactions,&UnitStats::firing,&UnitStats::throwing,&UnitStats::melee,&UnitStats::strength};
\tsize_t c = 1;
\tfor (auto p : st) { int cap = std::min(tc.*p, sc.*p); _lstSoldiers->setCellColor(row, c++, (bs->*p < cap) ? bc : 241); }
}""", t, count=1, flags=re.S)
    t = re.sub(r"\t\tauto soldier = _base->getSoldiers\(\)->at\(_sel\);\s*if \(_game->isCtrlPressed\(\)\)\s*\{.*?\}\n", "\t\tauto soldier = _base->getSoldiers()->at(_sel);\n", t, count=1, flags=re.S)
    rmb = "\telse if (action->getDetails()->button.button == SDL_BUTTON_RIGHT)\n\t{\n\t\t_doNotReset = true;\n\t\t_game->pushState(new SoldierInfoState(_base, _sel, true, true));\n\t}"
    if "SDL_BUTTON_MIDDLE)" not in t:
        t = t.replace(rmb, rmb + "\n\telse if (action->getDetails()->button.button == SDL_BUTTON_MIDDLE)\n\t{\n\t\tif (_game->isCtrlPressed())\n\t\t\t_game->pushState(new TrainingStatCapsState(_base->getSoldiers()->at(_sel), _btnPlus->getPressed()));\n\t}", 1)
    t = t.replace('\t\t\t_lstSoldiers->setRowColor(_sel, _lstSoldiers->getColor());\n\t\t\t_space++;\n\t\t\t_txtRemaining->setText(tr("STR_REMAINING_TRAINING_FACILITY_CAPACITY").arg(_space));\n\t\t\tsoldier->setTraining(false);', '\t\t\t_space++;\n\t\t\t_txtRemaining->setText(tr("STR_REMAINING_TRAINING_FACILITY_CAPACITY").arg(_space));\n\t\t\tsoldier->setTraining(false);\n\t\t\tColourTrainingStats(_sel);', 1)
    t = t.replace('\t\t_lstSoldiers->setCellText(row, _lstSoldiers->getColumnAmount() - 1, tr(status).c_str());\n\t\t_lstSoldiers->setRowColor(row, _lstSoldiers->getColor());', '\t\t_lstSoldiers->setCellText(row, _lstSoldiers->getColumnAmount() - 1, tr(status).c_str());\n\t\tColourTrainingStats(row);', 1)
    return t

def p_proj(t):
    if "TrainingStatCapsState.cpp" in t: return t
    for n in ("AllocateTrainingState.cpp", "AllocateTrainingState.h"):
        t = re.sub(rf"^([^\r\n]*{re.escape(n)}[^\r\n]*)$", lambda m, x=n: m.group(1) + "\n" + m.group(1).replace(x, x.replace("AllocateTrainingState", "TrainingStatCapsState")), t, count=1, flags=re.M)
    return t

ed("src/Basescape/AllocateTrainingState.cpp", p_alloc)
for r in ("src/CMakeLists.txt", "src/Basescape/CMakeLists.txt"): ed(r, p_proj)
for e in ("*.vcxproj", "*.vcxproj.filters"):
    for f in ROOT.rglob(e): ed(str(f.relative_to(ROOT)), p_proj)
for y in ROOT.rglob("*.yml"):
    raw = y.read_bytes()
    t = raw.decode("utf-8", "ignore")
    if "STR_CURSOR_PSIONIC_SKILL:" in t and "STR_TRAINING_CAPS_HEADER:" not in t:
        eol = "\r\n" if b"\r\n" in raw else "\n"
        v = '"ТЕК / МАКС"' if re.search(r"^\s*ru\s*:", t, re.M) else '"CUR / MAX"'
        y.write_bytes((t.rstrip() + f"\n  STR_TRAINING_CAPS_HEADER: {v}\n").replace("\r\n", "\n").replace("\n", eol).encode("utf-8"))
        print("[PATCHED]", y.relative_to(ROOT))
