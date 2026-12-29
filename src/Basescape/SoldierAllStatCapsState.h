#pragma once
#include <sstream>
#include <vector>
#include "../Engine/State.h"
#include "../Engine/Game.h"
#include "../Engine/Language.h"
#include "../Engine/Options.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextButton.h"
#include "../Savegame/Soldier.h"
#include "../Savegame/SavedGame.h"
#include "../Mod/Mod.h"
#include "../Mod/RuleInterface.h"
#include "../Mod/RuleSoldier.h"
#include "../Mod/Unit.h"
namespace OpenXcom {
class SoldierAllStatCapsState : public State {
	Window *_w; Text *_tT, *_tC, *_tS, *_tP; std::vector<Text*> _n, _v; std::vector<bool> _m; TextButton *_ok; const Soldier *_s;
public:
	SoldierAllStatCapsState(const Soldier *s) : _s(s) {
		_screen = false;
		const UnitStats *b = _s->getCurrentStats(), sc = _s->getRules()->getStatCaps();
		struct R { const char *l; UnitStats::Ptr p; bool on; } all[] = {
			{"STR_TIME_UNITS",&UnitStats::tu,1},{"STR_STAMINA",&UnitStats::stamina,1},{"STR_HEALTH",&UnitStats::health,1},
			{"STR_BRAVERY",&UnitStats::bravery,1},{"STR_REACTIONS",&UnitStats::reactions,1},{"STR_FIRING_ACCURACY",&UnitStats::firing,1},
			{"STR_THROWING_ACCURACY",&UnitStats::throwing,1},{"STR_MELEE_ACCURACY",&UnitStats::melee,1},{"STR_STRENGTH",&UnitStats::strength,1},
			{"STR_MANA_POOL",&UnitStats::mana,_game->getMod()->isManaFeatureEnabled()&&_game->getSavedGame()->isManaUnlocked(_game->getMod())},
			{"STR_PSIONIC_STRENGTH",&UnitStats::psiStrength,b->psiSkill>0||(Options::psiStrengthEval&&_game->getSavedGame()->isResearched(_game->getMod()->getPsiRequirements()))},
			{"STR_PSIONIC_SKILL",&UnitStats::psiSkill,b->psiSkill>0||sc.psiSkill>0}
		};
		std::vector<R> rows; for (auto &r : all) if (r.on) rows.push_back(r);
		int cnt = (int)rows.size(), h = 78 + cnt * 10, wy = (200 - h) / 2;
		_w = new Window(this, 224, h, 48, wy, POPUP_BOTH); _tT = new Text(208, 17, 56, wy + 6);
		_tC = new Text(208, 9, 56, wy + 23); _tS = new Text(130, 9, 60, wy + 35);
		_tP = new Text(64, 9, 180, wy + 35); _ok = new TextButton(120, 16, 100, wy + h - 22);
		setInterface("allocateMartial");
		add(_w,"window","allocateMartial"); add(_tT,"text","allocateMartial"); add(_tC,"text","allocateMartial");
		add(_tS,"text","allocateMartial"); add(_tP,"text","allocateMartial"); add(_ok,"button","allocateMartial");
		for (int i = 0; i < cnt; ++i) {
			Text *tn = new Text(130, 9, 60, wy + 47 + i * 10), *tv = new Text(64, 9, 180, wy + 47 + i * 10);
			add(tn,"list","allocateMartial"); add(tv,"list","allocateMartial"); _n.push_back(tn); _v.push_back(tv);
			int cur = b->*(rows[i].p), cap = sc.*(rows[i].p); _m.push_back(cur >= cap);
			std::ostringstream ss; ss << cur << " / " << cap; tn->setText(tr(rows[i].l)); tv->setAlign(ALIGN_RIGHT); tv->setText(ss.str());
		}
		centerAllSurfaces(); setWindowBackground(_w, "allocateMartial");
		_tT->setBig(); _tT->setAlign(ALIGN_CENTER); _tT->setText(_s->getName(false, 24));
		_tC->setAlign(ALIGN_CENTER); _tC->setText(tr(_s->getRules()->getType()));
		_tS->setText(tr("STR_STATISTIC")); _tP->setAlign(ALIGN_RIGHT); _tP->setText(tr("STR_TRAINING_CAPS_HEADER"));
		_ok->setText(tr("STR_OK")); _ok->onMouseClick((ActionHandler)&SoldierAllStatCapsState::btnOkClick);
		_ok->onKeyboardPress((ActionHandler)&SoldierAllStatCapsState::btnOkClick, Options::keyCancel);
		_ok->onKeyboardPress((ActionHandler)&SoldierAllStatCapsState::btnOkClick, Options::keyOk);
	}
	void init() override {
		State::init(); const Element *elClass = _game->getMod()->getInterface("allocateMartial")->getElementOptional("soldierClass");
		_tC->setColor(elClass ? elClass->color : _tC->getSecondaryColor()); bool all = true; for (bool x : _m) if (!x) all = false;
		const Element *elCols = _game->getMod()->getInterface("allocateMartial")->getElementOptional("statCapsColors");
		Uint8 cNorm = elCols ? elCols->color : 213, cMax = elCols ? elCols->color2 : 241, cAll = elCols ? elCols->border : 246;
		for (size_t i = 0; i < _n.size(); ++i) { Uint8 c = all ? cAll : (_m[i] ? cMax : cNorm); _n[i]->setColor(c); _v[i]->setColor(c); }
	}
	void btnOkClick(Action *) { _game->popState(); }
};
}
