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

#include "ExtendedInventoryLinksState.h"
#include "InventoryState.h"
#include "../Basescape/SoldierBonusState.h"
#include "../Basescape/SoldierDiaryPerformanceState.h"
#include "../Engine/Game.h"
#include "../Engine/Action.h"
#include "../Engine/Options.h"
#include "../Engine/Unicode.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextButton.h"
#include "../Menu/NotesState.h"
#include "../Savegame/SavedBattleGame.h"
#include "../Savegame/SavedGame.h"
#include "../Savegame/Base.h"
#include "../Savegame/BattleUnit.h"
#include "../Savegame/Soldier.h"

namespace OpenXcom
{

/**
 * Initializes all the elements in the ExtendedInventoryLinksState screen.
 */
ExtendedInventoryLinksState::ExtendedInventoryLinksState(InventoryState* parent, SavedBattleGame* save, bool inBase, bool beforeMission) : _parent(parent), _save(save)
{
	_screen = false;

	// Create objects
	_window = new Window(this, 256, inBase ? 196 : 196-14, 32, inBase ? 2 : 2+14, POPUP_BOTH);
	_txtTitle = new Text(220, 17, 50, inBase ? 18 : 18+23);
	if (Options::oxceFatFingerLinks)
	{
		_btnArmor = new TextButton(116, 24, 44, 36);
		_btnAvatar = new TextButton(116, 24, 161, 36);
		_btnEquipmentSave = new TextButton(116, 24, 44, 62);
		_btnEquipmentLoad = new TextButton(116, 24, 161, 62);
		_btnPersonalSave = new TextButton(116, 24, 44, 88);
		_btnPersonalLoad = new TextButton(116, 24, 161, 88);
		_btnNotes = new TextButton(116, 24, 44, 114);
		_btnUfopedia = new TextButton(116, 24, 161, 114);
		_btnSoldierBonuses = new TextButton(116, 24, 44, 140);
		_btnSoldierAwards = new TextButton(116, 24, 161, 140);
		_btnAutoEquip = new TextButton(116, 24, 44, 166);
		_btnOk = new TextButton(116, 24, 161, 166);
	}
	else
	{
		_btnArmor = new TextButton(220, 12, 50, 36);
		_btnAvatar = new TextButton(220, 12, 50, 49);
		_btnEquipmentSave = new TextButton(220, 12, 50, 62);
		_btnEquipmentLoad = new TextButton(220, 12, 50, 75);
		_btnPersonalSave = new TextButton(220, 12, 50, 88);
		_btnPersonalLoad = new TextButton(220, 12, 50, 101);
		_btnNotes = new TextButton(220, 12, 50, 114);
		_btnUfopedia = new TextButton(220, 12, 50, 127);
		_btnAutoEquip = new TextButton(220, 12, 50, 140);
		_btnSoldierBonuses = new TextButton(220, 12, 50, 153);
		_btnSoldierAwards = new TextButton(220, 12, 50, 166);
		_btnOk = new TextButton(220, 12, 50, 179);
	}

	// Set palette
	setInterface("oxceLinks", false, _save);

	add(_window, "window", "oxceLinks");
	add(_txtTitle, "text", "oxceLinks");
	add(_btnOk, "button", "oxceLinks");

	add(_btnArmor, "button", "oxceLinks");
	add(_btnAvatar, "button", "oxceLinks");
	add(_btnEquipmentSave, "button", "oxceLinks");
	add(_btnEquipmentLoad, "button", "oxceLinks");
	add(_btnPersonalSave, "button", "oxceLinks");
	add(_btnPersonalLoad, "button", "oxceLinks");
	add(_btnNotes, "button", "oxceLinks");
	add(_btnUfopedia, "button", "oxceLinks");
	add(_btnAutoEquip, "button", "oxceLinks");
	add(_btnSoldierBonuses, "button", "oxceLinks");
	add(_btnSoldierAwards, "button", "oxceLinks");

	centerAllSurfaces();

	// Set up objects
	setWindowBackground(_window, "oxceLinks");

	_txtTitle->setBig();
	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(tr("STR_EXTENDED_LINKS"));

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&ExtendedInventoryLinksState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&ExtendedInventoryLinksState::btnOkClick, Options::keyCancel);

	_btnArmor->setText(tr("STR_INVENTORY_ARMOR"));
	_btnArmor->onMouseClick((ActionHandler)&ExtendedInventoryLinksState::btnArmorClick);
	_btnArmor->setVisible(inBase);

	_btnAvatar->setText(tr("STR_INVENTORY_AVATAR"));
	_btnAvatar->onMouseClick((ActionHandler)&ExtendedInventoryLinksState::btnAvatarClick);
	_btnAvatar->setVisible(inBase);

	_btnEquipmentSave->setText(tr("STR_SAVE_EQUIPMENT_TEMPLATE"));
	_btnEquipmentSave->onMouseClick((ActionHandler)&ExtendedInventoryLinksState::btnEquipmentSaveClick);
	_btnEquipmentSave->setVisible(beforeMission);

	_btnEquipmentLoad->setText(tr("STR_LOAD_EQUIPMENT_TEMPLATE"));
	_btnEquipmentLoad->onMouseClick((ActionHandler)&ExtendedInventoryLinksState::btnEquipmentLoadClick);
	_btnEquipmentLoad->setVisible(beforeMission);

	_btnPersonalSave->setText(tr("STR_SAVE_PERSONAL_EQUIPMENT"));
	_btnPersonalSave->onMouseClick((ActionHandler)&ExtendedInventoryLinksState::btnPersonalSaveClick);
	_btnPersonalSave->setVisible(beforeMission);

	_btnPersonalLoad->setText(tr("STR_LOAD_PERSONAL_EQUIPMENT"));
	_btnPersonalLoad->onMouseClick((ActionHandler)&ExtendedInventoryLinksState::btnPersonalLoadClick);
	_btnPersonalLoad->setVisible(beforeMission);

	_btnNotes->setText(tr("STR_NOTES"));
	_btnNotes->onMouseClick((ActionHandler)&ExtendedInventoryLinksState::btnNotesClick);

	_btnUfopedia->setText(tr("STR_UFOPAEDIA"));
	_btnUfopedia->onMouseClick((ActionHandler)&ExtendedInventoryLinksState::btnUfopediaClick);

	_btnAutoEquip->setText(tr("STR_AUTO_EQUIP"));
	_btnAutoEquip->onMouseClick((ActionHandler)&ExtendedInventoryLinksState::btnAutoEquipClick);
	_btnAutoEquip->setVisible(beforeMission);

	bool hasGeoscapeSoldier = false;
	BattleUnit *selectedUnit = _save->getSelectedUnit();
	if (selectedUnit && selectedUnit->getGeoscapeSoldier())
	{
		hasGeoscapeSoldier = true;
	}

	_btnSoldierBonuses->setText(tr("STR_BONUSES"));
	_btnSoldierBonuses->onMouseClick((ActionHandler)&ExtendedInventoryLinksState::btnSoldierBonusesClick);
	_btnSoldierBonuses->setVisible(hasGeoscapeSoldier);

	_btnSoldierAwards->setText(tr("STR_AWARDS"));
	_btnSoldierAwards->onMouseClick((ActionHandler)&ExtendedInventoryLinksState::btnSoldierAwardsClick);
	_btnSoldierAwards->setVisible(hasGeoscapeSoldier && !_game->getMod()->getCommendationsList().empty());

	applyBattlescapeTheme("oxceLinks");
}

void ExtendedInventoryLinksState::btnArmorClick(Action *)
{
	_game->popState();
	_parent->btnArmorClick(nullptr);
}

void ExtendedInventoryLinksState::btnAvatarClick(Action *)
{
	_game->popState();
	_parent->btnArmorClickRight(nullptr);
}

void ExtendedInventoryLinksState::btnEquipmentSaveClick(Action *)
{
	_game->popState();
	_parent->btnInventorySaveClick(nullptr);
}

void ExtendedInventoryLinksState::btnEquipmentLoadClick(Action *)
{
	_game->popState();
	_parent->btnInventoryLoadClick(nullptr);
}

void ExtendedInventoryLinksState::btnPersonalSaveClick(Action *)
{
	_game->popState();
	_parent->btnCreatePersonalTemplateClick(nullptr);
}

void ExtendedInventoryLinksState::btnPersonalLoadClick(Action *)
{
	_game->popState();
	_parent->btnApplyPersonalTemplateClick(nullptr);
}

void ExtendedInventoryLinksState::btnNotesClick(Action *)
{
	_game->popState();
	_game->pushState(new NotesState(OPT_BATTLESCAPE));
}

void ExtendedInventoryLinksState::btnUfopediaClick(Action *)
{
	_game->popState();
	_parent->btnUfopaediaClick(nullptr);
}

void ExtendedInventoryLinksState::btnAutoEquipClick(Action *)
{
	_game->popState();
	_parent->onAutoequip(nullptr);
}

void ExtendedInventoryLinksState::btnSoldierBonusesClick(Action *)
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

void ExtendedInventoryLinksState::btnSoldierAwardsClick(Action *)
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

/**
 * Returns to the previous screen.
 * @param action Pointer to an action.
 */
void ExtendedInventoryLinksState::btnOkClick(Action *)
{
	_game->popState();
}

}
