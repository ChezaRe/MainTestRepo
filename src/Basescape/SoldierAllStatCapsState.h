#pragma once
#include <algorithm>
#include <sstream>
#include <vector>
#include "../Engine/State.h"
#include "../Engine/Game.h"
#include "../Engine/Language.h"
#include "../Engine/Options.h"
#include "../Engine/Action.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextButton.h"
#include "../Savegame/Soldier.h"
#include "../Savegame/BattleUnit.h"
#include "../Savegame/SavedGame.h"
#include "../Savegame/SavedBattleGame.h"
#include "../Battlescape/BattlescapeGame.h"
#include "../Battlescape/BattlescapeState.h"
#include "../Battlescape/Map.h"
#include "../Battlescape/Camera.h"
#include "../Mod/Mod.h"
#include "../Mod/RuleInterface.h"
#include "../Mod/RuleSoldier.h"
#include "../Mod/Unit.h"

namespace OpenXcom {
class SoldierAllStatCapsState : public State {
	Window *_w;
	Text *_tT, *_tC, *_tS, *_tP;
	Text *_n[12], *_v[12];
	TextButton *_ok;
	const Soldier *_s;
	const BattleUnit *_bu;

	static void getPrimaryGainRange(int exp, int &minG, int &maxG) {
		if (exp > 10)      { minG = 2; maxG = 6; }
		else if (exp > 5)  { minG = 1; maxG = 4; }
		else if (exp > 2)  { minG = 1; maxG = 3; }
		else if (exp > 0)  { minG = 0; maxG = 1; }
		else               { minG = 0; maxG = 0; }
	}

	void refreshStats() {
		_tT->setText(_s->getName(false, 24));
		_tC->setText(tr(_s->getRules()->getType()));

		const UnitStats *b = _s->getCurrentStats();
		const UnitStats sc = _s->getRules()->getStatCaps();
		const UnitStats *exp = _bu ? _bu->getExpStats() : nullptr;
		const bool anyExp = exp && (
			exp->bravery > 0 || exp->reactions > 0 || exp->firing > 0 ||
			exp->psiSkill > 0 || exp->psiStrength > 0 || exp->melee > 0 ||
			exp->mana > 0 || (Mod::EXTENDED_EXPERIENCE_AWARD_SYSTEM && exp->throwing > 0)
		);

		struct R { const char *l; UnitStats::Ptr p; bool on; } all[12] = {
			{"STR_TIME_UNITS",&UnitStats::tu,true},
			{"STR_STAMINA",&UnitStats::stamina,true},
			{"STR_HEALTH",&UnitStats::health,true},
			{"STR_BRAVERY",&UnitStats::bravery,true},
			{"STR_REACTIONS",&UnitStats::reactions,true},
			{"STR_FIRING_ACCURACY",&UnitStats::firing,true},
			{"STR_THROWING_ACCURACY",&UnitStats::throwing,true},
			{"STR_MELEE_ACCURACY",&UnitStats::melee,true},
			{"STR_STRENGTH",&UnitStats::strength,true},
			{"STR_MANA_POOL",&UnitStats::mana,_game->getMod()->isManaFeatureEnabled()&&_game->getSavedGame()->isManaUnlocked(_game->getMod())},
			{"STR_PSIONIC_STRENGTH",&UnitStats::psiStrength,b->psiSkill>0||(Options::psiStrengthEval&&_game->getSavedGame()->isResearched(_game->getMod()->getPsiRequirements()))},
			{"STR_PSIONIC_SKILL",&UnitStats::psiSkill,b->psiSkill>0||sc.psiSkill>0}
		};

		const RuleInterface *ui = _game->getMod()->getInterface("allocateMartial");
		const Element *elClass = ui ? ui->getElementOptional("soldierClass") : nullptr;
		_tC->setColor(elClass ? elClass->color : _tC->getSecondaryColor());
		const Element *elCols = ui ? ui->getElementOptional("statCapsColors") : nullptr;
		Uint8 cNorm = elCols ? elCols->color : 213, cMax = elCols ? elCols->color2 : 241, cAll = elCols ? elCols->border : 246;

		bool allMaxed = true;
		bool maxed[12] = { false };
		int row = 0;

		for (int i = 0; i < 12; ++i) {
			if (!all[i].on) continue;
			UnitStats::Ptr ptr = all[i].p;
			int cur = b->*ptr;
			int cap = sc.*ptr;
			maxed[row] = (cur >= cap);
			if (!maxed[row]) allMaxed = false;

			int minG = 0, maxG = 0;
			if (exp && !maxed[row]) {
				int diff = cap - cur;
				if (ptr == &UnitStats::bravery) {
					if (exp->bravery > 0) {
						minG = (exp->bravery > 10) ? 10 : 0;
						maxG = 10;
					}
				} else if (ptr == &UnitStats::reactions || ptr == &UnitStats::firing ||
					ptr == &UnitStats::throwing || ptr == &UnitStats::melee ||
					ptr == &UnitStats::psiStrength || ptr == &UnitStats::psiSkill ||
					(ptr == &UnitStats::mana && _game->getMod()->isManaTrainingPrimary())) {
					getPrimaryGainRange(exp->*ptr, minG, maxG);
				} else if (anyExp) {
					if (ptr == &UnitStats::tu || ptr == &UnitStats::health || ptr == &UnitStats::strength ||
						(ptr == &UnitStats::mana && _game->getMod()->isManaTrainingSecondary())) {
						minG = 0;
						maxG = diff / 10 + 2;
					} else if (ptr == &UnitStats::stamina) {
						minG = 0;
						maxG = diff / 15 + 2;
					}
				}
				minG = std::min(minG, diff);
				maxG = std::min(maxG, diff);
			}

			std::ostringstream ss;
			if (maxG > 0) {
				if (minG == maxG) {
					ss << "(+" << maxG << ") ";
				} else {
					ss << "(+" << minG << ".." << maxG << ") ";
				}
			}
			ss << cur << " / " << cap;

			_n[row]->setVisible(true);
			_v[row]->setVisible(true);
			_n[row]->setText(tr(all[i].l));
			_v[row]->setText(ss.str());
			++row;
		}

		for (int i = row; i < 12; ++i) {
			_n[i]->setVisible(false);
			_v[i]->setVisible(false);
		}

		for (int i = 0; i < row; ++i) {
			Uint8 c = allMaxed ? cAll : (maxed[i] ? cMax : cNorm);
			_n[i]->setColor(c);
			_v[i]->setColor(c);
		}
	}

	void switchBattleSoldier(int dir) {
		if (!_bu) return;
		SavedBattleGame *battle = _game->getSavedGame()->getSavedBattle();
		if (!battle) return;

		BattlescapeState *bs = battle->getBattleState();
		if (bs && !bs->allowButtons()) return;

		std::vector<BattleUnit*> units;
		for (auto *u : *battle->getUnits()) {
			if (u->getFaction() == FACTION_PLAYER && !u->isOut() && u->getGeoscapeSoldier()) {
				units.push_back(u);
			}
		}
		if (units.size() <= 1) return;

		auto it = std::find(units.begin(), units.end(), _bu);
		size_t idx = (it != units.end()) ? (size_t)std::distance(units.begin(), it) : 0;
		if (dir > 0) {
			idx = (idx + 1) % units.size();
		} else {
			idx = (idx + units.size() - 1) % units.size();
		}

		_bu = units[idx];
		_s = _bu->getGeoscapeSoldier();
		battle->setSelectedUnit(const_cast<BattleUnit*>(_bu));
		if (BattlescapeGame *bg = battle->getBattleGame()) {
			bg->cancelAllActions();
			bg->getCurrentAction()->actor = const_cast<BattleUnit*>(_bu);
			bg->setupCursor();
			if (bs) {
				bs->updateSoldierInfo();
				if (!_game->isShiftPressed(true)) {
					bs->getMap()->getCamera()->centerOnPosition(_bu->getPosition());
				}
				bs->getMap()->draw();
			}
		}
		refreshStats();
	}
public:
	SoldierAllStatCapsState(const Soldier *s, const BattleUnit *bu = nullptr) : _s(s), _bu(bu) {
		_screen = false;
		const int cnt = 12, h = 78 + cnt * 10, wy = (200 - h) / 2;
		_w = new Window(this, 244, h, 38, wy, POPUP_BOTH);
		_tT = new Text(228, 17, 46, wy + 6);
		_tC = new Text(228, 9, 46, wy + 23);
		_tS = new Text(122, 9, 50, wy + 35);
		_tP = new Text(96, 9, 174, wy + 35);
		_ok = new TextButton(120, 16, 100, wy + h - 22);

		setInterface("allocateMartial");
		add(_w,"window","allocateMartial"); add(_tT,"text","allocateMartial"); add(_tC,"text","allocateMartial");
		add(_tS,"text","allocateMartial"); add(_tP,"text","allocateMartial"); add(_ok,"button","allocateMartial");

		for (int i = 0; i < cnt; ++i) {
			_n[i] = new Text(122, 9, 50, wy + 47 + i * 10);
			_v[i] = new Text(96, 9, 174, wy + 47 + i * 10);
			add(_n[i],"list","allocateMartial");
			add(_v[i],"list","allocateMartial");
			_v[i]->setAlign(ALIGN_RIGHT);
		}

		centerAllSurfaces();
		setWindowBackground(_w, "allocateMartial");
		_tT->setBig(); _tT->setAlign(ALIGN_CENTER);
		_tC->setAlign(ALIGN_CENTER);
		_tS->setText(tr("STR_STATISTIC")); _tP->setAlign(ALIGN_RIGHT); _tP->setText(tr("STR_TRAINING_CAPS_HEADER"));
		_ok->setText(tr("STR_OK")); _ok->onMouseClick((ActionHandler)&SoldierAllStatCapsState::btnOkClick);
		_ok->onKeyboardPress((ActionHandler)&SoldierAllStatCapsState::btnOkClick, Options::keyCancel);
		_ok->onKeyboardPress((ActionHandler)&SoldierAllStatCapsState::btnOkClick, Options::keyOk);
	}
	void init() override {
		State::init();
		refreshStats();
	}
	void handle(Action *action) override {
		State::handle(action);
		if (action->getDetails()->type == SDL_MOUSEBUTTONDOWN) {
			if (action->getDetails()->button.button == SDL_BUTTON_WHEELUP) {
				switchBattleSoldier(-1);
			} else if (action->getDetails()->button.button == SDL_BUTTON_WHEELDOWN) {
				switchBattleSoldier(1);
			}
		}
	}
	void btnOkClick(Action *) { _game->popState(); }
};
}
