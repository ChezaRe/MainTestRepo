#include <sstream>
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

namespace OpenXcom
{

TrainingStatCapsState::TrainingStatCapsState(const Soldier *soldier, bool includeBonuses)
	: _soldier(soldier), _includeBonuses(includeBonuses)
{
	_screen = false;
	_window = new Window(this, 224, 152, 48, 24, POPUP_BOTH);
	_txtTitle = new Text(208, 17, 56, 32);
	_txtStat = new Text(130, 9, 60, 52);
	_txtProgress = new Text(74, 9, 190, 52);
	_lstStats = new TextList(200, 72, 60, 64);
	_btnOk = new TextButton(120, 16, 100, 152);

	setInterface("allocateMartial");
	add(_window, "window", "allocateMartial");
	add(_txtTitle, "text", "allocateMartial");
	add(_txtStat, "text", "allocateMartial");
	add(_txtProgress, "text", "allocateMartial");
	add(_lstStats, "list", "allocateMartial");
	add(_btnOk, "button", "allocateMartial");
	centerAllSurfaces();

	setWindowBackground(_window, "allocateMartial");
	_txtTitle->setBig();
	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(_soldier->getName(false, 24));

	_txtStat->setText(tr("STR_STATISTIC"));
	_txtProgress->setAlign(ALIGN_RIGHT);
	_txtProgress->setText(tr("STR_TRAINING_CAPS_HEADER"));

	_lstStats->setColumns(2, 130, 70);
	_lstStats->setAlign(ALIGN_RIGHT, 1);
	_lstStats->setBackground(_window);
	_lstStats->setMargin(2);

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&TrainingStatCapsState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&TrainingStatCapsState::btnOkClick, Options::keyCancel);
	_btnOk->onKeyboardPress((ActionHandler)&TrainingStatCapsState::btnOkClick, Options::keyOk);

	const UnitStats *baseStats = _soldier->getCurrentStats();
	const UnitStats *shownStats = _includeBonuses ? _soldier->getStatsWithSoldierBonusesOnly() : baseStats;
	const UnitStats tCaps = _soldier->getRules()->getTrainingStatCaps();
	const UnitStats sCaps = _soldier->getRules()->getStatCaps();

	struct Row { const char *lbl; UnitStats::Ptr ptr; };
	const Row rows[] = {
		{ "STR_TIME_UNITS",        &UnitStats::tu },
		{ "STR_STAMINA",           &UnitStats::stamina },
		{ "STR_HEALTH",            &UnitStats::health },
		{ "STR_REACTIONS",         &UnitStats::reactions },
		{ "STR_FIRING_ACCURACY",   &UnitStats::firing },
		{ "STR_THROWING_ACCURACY", &UnitStats::throwing },
		{ "STR_MELEE_ACCURACY",    &UnitStats::melee },
		{ "STR_STRENGTH",          &UnitStats::strength },
	};

	int idx = 0;
	for (const auto &r : rows)
	{
		const int cur = baseStats->*(r.ptr);
		const int vis = shownStats->*(r.ptr);
		const int cap = std::min(tCaps.*(r.ptr), sCaps.*(r.ptr));
		std::ostringstream ss;
		ss << vis << " / " << cap;
		_lstStats->addRow(2, tr(r.lbl).c_str(), ss.str().c_str());
		_lstStats->setRowColor(idx++, (cur >= cap) ? 241 : _lstStats->getColor());
	}
}

TrainingStatCapsState::~TrainingStatCapsState() {}
void TrainingStatCapsState::btnOkClick(Action *) { _game->popState(); }
}
