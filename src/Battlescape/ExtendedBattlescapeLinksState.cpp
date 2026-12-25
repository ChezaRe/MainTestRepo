/*
 * Copyright 2010-2021 OpenXcom Developers.
 *
 * This file is part of OpenXcom.
 *
 * OpenXcom is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * OpenXcom is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with OpenXcom.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "ExtendedBattlescapeLinksState.h"
#include "BattlescapeGame.h"
#include "BattlescapeState.h"
#include "BriefingState.h"
#include "InfoboxState.h"
#include "Map.h"
#include "NoExperienceState.h"
#include "TurnDiaryState.h"
#include "../Basescape/SoldierBonusState.h"
#include "../Basescape/SoldierDiaryPerformanceState.h"
#include "../Engine/Game.h"
#include "../Engine/Action.h"
#include "../Engine/Options.h"
#include "../Engine/Unicode.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextButton.h"
#include "../Interface/TextEdit.h"
#include "../Menu/NotesState.h"
#include "../Mod/Mod.h"
#include "../Savegame/HitLog.h"
#include "../Savegame/SavedBattleGame.h"
#include "../Savegame/SavedGame.h"
#include "../Savegame/Base.h"
#include "../Savegame/BattleUnit.h"
#include "../Savegame/Soldier.h"

namespace OpenXcom
{

/**
 * Initializes all the elements in the ExtendedBattlescapeLinksState screen.
 */
ExtendedBattlescapeLinksState::ExtendedBattlescapeLinksState(BattlescapeState* parent, SavedBattleGame* save) : _parent(parent), _save(save)
{
	_screen = false;

	// Create objects
	_window = new Window(this, 256, 196, 32, 2, POPUP_BOTH);
	_txtTitle = new Text(220, 17, 50, 18);
	if (Options::oxceFatFingerLinks)
	{
		_btnTouch = new TextButton(116, 24, 44, 36);
		_btnNightVision = new TextButton(116, 24, 161, 36);
		_btnPersonalLights = new TextButton(116, 24, 44, 62);
		_btnBrightness = new TextButton(116, 24, 161, 62);
		_btnTurnDiary = new TextButton(116, 24, 44, 88);
		_btnBriefing = new TextButton(116, 24, 161, 88);
		_btnNotes = new TextButton(116, 24, 44, 114);
		_btnMusic = new TextButton(116, 24, 161, 114);
		_btnSoldierBonuses = new TextButton(116, 24, 44, 140);
		_btnSoldierDiary = new TextButton(116, 24, 161, 140);
		_btnKillAll = new TextButton(116, 24, 44, 166);
		_btnOk = new TextButton(116, 24, 161, 166);
	}
	else
	{
		_btnTouch = new TextButton(220, 12, 50, 36);
		_btnNightVision = new TextButton(220, 12, 50, 49);
		_btnPersonalLights = new TextButton(220, 12, 50, 62);
		_btnBrightness = new TextButton(220, 12, 50, 75);
		_btnTurnDiary = new TextButton(220, 12, 50, 88);
		_btnBriefing = new TextButton(220, 12, 50, 101);
		_btnNotes = new TextButton(220, 12, 50, 114);
		_btnMusic = new TextButton(220, 12, 50, 127);
		_btnSoldierBonuses = new TextButton(220, 12, 50, 140);
		_btnSoldierDiary = new TextButton(220, 12, 50, 153);
		_btnKillAll = new TextButton(220, 12, 50, 166);
		_btnOk = new TextButton(220, 12, 50, 179);
	}

	// Set palette
	setInterface("oxceLinks", false, _save);

	add(_window, "window", "oxceLinks");
	add(_txtTitle, "text", "oxceLinks");
	add(_btnOk, "button", "oxceLinks");

	add(_btnTouch, "button", "oxceLinks");
	add(_btnNightVision, "button", "oxceLinks");
	add(_btnPersonalLights, "button", "oxceLinks");
	add(_btnBrightness, "button", "oxceLinks");
	add(_btnTurnDiary, "button", "oxceLinks");
	add(_btnBriefing, "button", "oxceLinks");
	add(_btnNotes, "button", "oxceLinks");
	add(_btnMusic, "button", "oxceLinks");
	add(_btnSoldierBonuses, "button", "oxceLinks");
	add(_btnSoldierDiary, "button", "oxceLinks");
	add(_btnKillAll, "button", "oxceLinks");

	centerAllSurfaces();

	// Set up objects
	setWindowBackground(_window, "oxceLinks");

	_txtTitle->setBig();
	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(tr("STR_EXTENDED_LINKS"));

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&ExtendedBattlescapeLinksState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&ExtendedBattlescapeLinksState::btnOkClick, Options::keyCancel);

	_btnTouch->setText(tr("STR_TOGGLE_TOUCH_BUTTONS"));
	_btnTouch->onMouseClick((ActionHandler)&ExtendedBattlescapeLinksState::btnTouchClick);

	_btnNightVision->setText(tr("STR_TOGGLE_NIGHT_VISION"));
	_btnNightVision->onMouseClick((ActionHandler)&ExtendedBattlescapeLinksState::btnNightVisionClick);

	_btnPersonalLights->setText(tr("STR_TOGGLE_PERSONAL_LIGHTING"));
	_btnPersonalLights->onMouseClick((ActionHandler)&ExtendedBattlescapeLinksState::btnPersonalLightsClick);

	_btnBrightness->setText(tr("STR_TOGGLE_BRIGHTNESS"));
	_btnBrightness->onMouseClick((ActionHandler)&ExtendedBattlescapeLinksState::btnBrightnessClick);

	_btnTurnDiary->setText(tr("STR_HIT_LOG"));
	_btnTurnDiary->onMouseClick((ActionHandler)&ExtendedBattlescapeLinksState::btnTurnDiaryClick);

	_btnBriefing->setText(tr("STR_BRIEFING"));
	_btnBriefing->onMouseClick((ActionHandler)&ExtendedBattlescapeLinksState::btnBriefingClick);

	_btnNotes->setText(Options::oxceReplaceNotesLink ? tr("STR_NO_EXPERIENCE_YET") : tr("STR_NOTES"));
	_btnNotes->onMouseClick((ActionHandler)&ExtendedBattlescapeLinksState::btnNotesClick);

	_btnMusic->setText(tr("STR_SELECT_MUSIC_TRACK"));
	_btnMusic->onMouseClick((ActionHandler)&ExtendedBattlescapeLinksState::btnMusicClick);

	bool hasGeoscapeSoldier = false;
	BattleUnit *selectedUnit = _save->getSelectedUnit();
	if (selectedUnit && selectedUnit->getGeoscapeSoldier())
	{
		hasGeoscapeSoldier = true;
	}

	_btnSoldierBonuses->setText(tr("STR_BONUSES"));
	_btnSoldierBonuses->onMouseClick((ActionHandler)&ExtendedBattlescapeLinksState::btnSoldierBonusesClick);
	_btnSoldierBonuses->setVisible(hasGeoscapeSoldier);

	_btnSoldierDiary->setText(tr("STR_AWARDS"));
	_btnSoldierDiary->onMouseClick((ActionHandler)&ExtendedBattlescapeLinksState::btnSoldierDiaryClick);
	_btnSoldierDiary->setVisible(hasGeoscapeSoldier && !_game->getMod()->getCommendationsList().empty());

	if (Options::debug)
	{
		_btnKillAll->setText(_save->getDebugMode() ? tr("STR_DEBUG_KILL_ALL_ALIENS") : tr("STR_TOGGLE_DEBUG_MODE"));
	}
	else
	{
		_btnKillAll->setText(tr("STR_MULTI_LEVEL_VIEW"));
	}
	_btnKillAll->onMouseClick((ActionHandler)&ExtendedBattlescapeLinksState::btnKillAllClick);

	applyBattlescapeTheme("oxceLinks");
}

void ExtendedBattlescapeLinksState::btnTouchClick(Action *)
{
	_game->popState();
	_parent->toggleTouchButtons(false, false);
}

void ExtendedBattlescapeLinksState::btnNightVisionClick(Action *)
{
	_game->popState();
	_parent->btnNightVisionClick(nullptr);
}

void ExtendedBattlescapeLinksState::btnPersonalLightsClick(Action *)
{
	_game->popState();
	_parent->btnPersonalLightingClick(nullptr);
}

void ExtendedBattlescapeLinksState::btnBrightnessClick(Action *)
{
	_game->popState();
	_parent->getMap()->toggleDebugVisionMode();
}

void ExtendedBattlescapeLinksState::btnTurnDiaryClick(Action *)
{
	_game->popState();
	if (Options::oxceDisableHitLog)
	{
		_game->pushState(new InfoboxState(tr("STR_THIS_FEATURE_IS_DISABLED_4")));
	}
	else
	{
		// turn diary
		_game->pushState(new TurnDiaryState(_save->getHitLog()));
	}
}

void ExtendedBattlescapeLinksState::btnBriefingClick(Action *)
{
	_game->popState();
	_game->pushState(new BriefingState(0, 0, true));
}

void ExtendedBattlescapeLinksState::btnNotesClick(Action *)
{
	_game->popState();

	if (Options::oxceReplaceNotesLink)
		_game->pushState(new NoExperienceState());
	else
		_game->pushState(new NotesState(OPT_BATTLESCAPE));
}

void ExtendedBattlescapeLinksState::btnMusicClick(Action *)
{
	_game->popState();
	_parent->btnSelectMusicTrackClick(nullptr);
}

void ExtendedBattlescapeLinksState::btnSoldierBonusesClick(Action *)
{
	_game->popState();
	BattleUnit *unit = _save->getSelectedUnit();
	if (!unit || !unit->getGeoscapeSoldier())
		return;

	Soldier *targetSoldier = unit->getGeoscapeSoldier();
	for (Base *base : *_game->getSavedGame()->getBases())
	{
		auto *soldiers = base->getSoldiers();
		for (size_t i = 0; i < soldiers->size(); ++i)
		{
			if ((*soldiers)[i] == targetSoldier)
			{
				_game->pushState(new SoldierBonusState(base, i));
				return;
			}
		}
	}
}

void ExtendedBattlescapeLinksState::btnSoldierDiaryClick(Action *)
{
	_game->popState();
	BattleUnit *unit = _save->getSelectedUnit();
	if (!unit || !unit->getGeoscapeSoldier())
		return;

	Soldier *targetSoldier = unit->getGeoscapeSoldier();
	for (Base *base : *_game->getSavedGame()->getBases())
	{
		auto *soldiers = base->getSoldiers();
		for (size_t i = 0; i < soldiers->size(); ++i)
		{
			if ((*soldiers)[i] == targetSoldier)
			{
				_game->pushState(new SoldierDiaryPerformanceState(base, i, nullptr, DIARY_COMMENDATIONS));
				return;
			}
		}
	}
}

void ExtendedBattlescapeLinksState::btnKillAllClick(Action *)
{
	_game->popState();

	if (!Options::debug)
	{
		_parent->btnShowLayersClickOrig(nullptr);
		return;
	}

	if (_save->getDebugMode())
	{
		// kill all
		_parent->debug("Influenza bacterium dispersed");
		for (auto unit : *_save->getUnits())
		{
			if (unit->getOriginalFaction() == FACTION_HOSTILE && !unit->isOut())
			{
				unit->damage(Position(0, 0, 0), 1000, _game->getMod()->getDamageType(DT_MELEE), _save, { });
			}
		}
		_save->getBattleGame()->checkForCasualties(nullptr, BattleActionAttack{}, true, false);
		_save->getBattleGame()->handleState();
	}
	else
	{
		// enable debug mode
		_save->setDebugMode();
		_parent->debug("Debug Mode");
	}
}

/**
 * Returns to the previous screen.
 * @param action Pointer to an action.
 */
void ExtendedBattlescapeLinksState::btnOkClick(Action *)
{
	_game->popState();
}

}
