/*
 * Copyright 2010-2025 OpenXcom Developers.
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
#include "ItemLocationsState.h"
#include "TransferItemsState.h"
#include "../Engine/Action.h"
#include "../Engine/Game.h"
#include "../Mod/RuleItem.h"
#include "../Engine/LocalizedText.h"
#include "../Engine/Options.h"
#include "../Interface/TextButton.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextList.h"
#include "../Savegame/Base.h"
#include "../Savegame/ItemContainer.h"
#include "../Savegame/SavedGame.h"
#include "../Savegame/SavedBattleGame.h"
#include "../Savegame/Soldier.h"
#include <sstream>
#include "../Savegame/Transfer.h"

namespace OpenXcom
{

/**
 * Initializes all the elements on the UI.
 */
ItemLocationsState::ItemLocationsState(const RuleItem* selectedItem, SDLKey holdKey, Base *targetBase) : _base(targetBase), _item(selectedItem), _holdKey(holdKey)
{
	_screen = false;

	_window = new Window(this, 222, 144, 49, 32);
	_txtTitle = new Text(200, 9, 59, 42);
	_txtBase = new Text(98, 9, 59, 56);
	_txtQuantity = new Text(98, 9, 159, 56);
	_lstLocations = new TextList(186, 64, 57, 70);
	_btnOk = new TextButton(100, 16, 110, 150);

	// Set palette
	setInterface("itemLocations");

	add(_window, "window", "itemLocations");
	add(_txtTitle, "text", "itemLocations");
	add(_txtBase, "text", "itemLocations");
	add(_txtQuantity, "text", "itemLocations");
	add(_btnOk, "button", "itemLocations");
	add(_lstLocations, "list", "itemLocations");

	centerAllSurfaces();

	// Set up objects
	setWindowBackground(_window, "itemLocations");

	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(tr("STR_TOPIC").arg(tr(_item->getType())));

	_txtBase->setText(tr("STR_BASE"));
	_txtQuantity->setText(tr("STR_QUANTITY_UC"));

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&ItemLocationsState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&ItemLocationsState::btnOkClick, Options::keyCancel);

	_lstLocations->setColumns(3, 100, 40, 30);
	_lstLocations->setBackground(_window);
	_lstLocations->setMargin(2);
	_lstLocations->setSelectable(true);
	_lstLocations->onMouseClick((ActionHandler)&ItemLocationsState::lstLocationsClick);

	updateList();
}

void ItemLocationsState::updateList()
{
	_lstLocations->clearList();
	_bases.clear();

	for (auto* xbase : *_game->getSavedGame()->getBases())
	{
		int stored = xbase->getStorageItems()->getItem(_item);
		int total = 0;
		for (auto* xtransfer : *xbase->getTransfers())
		{
			if (xtransfer->getType() == TRANSFER_ITEM && xtransfer->getItems() == _item)
			{
				total += xtransfer->getQuantity();
			}
		}
		std::ostringstream ssInBase, ssInTransfer;
		ssInBase << stored;
		ssInTransfer << "+" << total;

		_lstLocations->addRow(3, xbase->getName().c_str(), ssInBase.str().c_str(), ssInTransfer.str().c_str());
		_bases.push_back(xbase);

		if (_base && xbase != _base && stored > 0)
		{
			_lstLocations->setRowColor(_bases.size() - 1, _lstLocations->getSecondaryColor());
		}
	}
}

void ItemLocationsState::init()
{
	State::init();
	updateList();
}

/**
 * Closes the window when the key that opened it (if any) is no longer held.
 */
void ItemLocationsState::think()
{
	State::think();
	if (_holdKey != SDLK_UNKNOWN && !SDL_GetKeyState(NULL)[_holdKey])
	{
		_game->popState();
	}
}

/**
 * Opens the transfer screen from the clicked base to the active base.
 */
void ItemLocationsState::lstLocationsClick(Action *action)
{
	if (!_game->isLeftClick(action, true) || !_base)
	{
		return;
	}
	// Pin the window open once the player interacts with the list via mouse click
	_holdKey = SDLK_UNKNOWN;

	size_t sel = _lstLocations->getSelectedRow();
	if (sel >= _bases.size())
	{
		return;
	}
	Base *selectedBase = _bases[sel];
	if (selectedBase != _base && selectedBase->getStorageItems()->getItem(_item) > 0)
	{
		_game->pushState(new TransferItemsState(selectedBase, _base, nullptr, _item));
	}
}

/**
 * Returns to the previous screen.
 * @param action Pointer to an action.
 */
void ItemLocationsState::btnOkClick(Action *)
{
	_game->popState();
}

/**
 * Builds the unit count window.
 */
UnitLocationsState::UnitLocationsState(const std::string &title, const RuleSoldier *soldier, const RuleItem *item, const RuleItem *corpse)
{
	_screen = false;

	_window = new Window(this, 222, 144, 49, 32);
	_txtTitle = new Text(200, 9, 59, 42);
	_txtBase = new Text(90, 9, 59, 56);
	_txtQuantity = new Text(52, 9, 151, 56);
	_txtCorpses = new Text(52, 9, 203, 56);
	_lstLocations = new TextList(196, 72, 57, 70);
	_btnOk = new TextButton(100, 16, 110, 150);

	SavedBattleGame *battle = _game->getSavedGame()->getSavedBattle();
	setInterface("itemLocations", true, battle);

	add(_window, "window", "itemLocations");
	add(_txtTitle, "text", "itemLocations");
	add(_txtBase, "text", "itemLocations");
	add(_txtQuantity, "text", "itemLocations");
	add(_txtCorpses, "text", "itemLocations");
	add(_btnOk, "button", "itemLocations");
	add(_lstLocations, "list", "itemLocations");

	centerAllSurfaces();

	setWindowBackground(_window, "itemLocations");

	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(tr(title));

	_txtBase->setText(tr("STR_BASE"));
	_txtQuantity->setText(corpse ? tr("STR_UNIT_LOCATIONS_ALIVE") : tr("STR_QUANTITY_UC"));
	_txtCorpses->setText(tr("STR_UNIT_LOCATIONS_CORPSES"));
	_txtCorpses->setVisible(corpse != 0);

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&UnitLocationsState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&UnitLocationsState::btnOkClick, Options::keyCancel);

	_lstLocations->setColumns(3, 92, 52, 52);
	_lstLocations->setBackground(_window);
	_lstLocations->setMargin(2);
	_lstLocations->setSelectable(true);

	// "in stores" or "in stores+in transit"
	auto format = [](int stored, int transit)
	{
		std::ostringstream ss;
		ss << stored;
		if (transit > 0)
		{
			ss << "+" << transit;
		}
		return ss.str();
	};

	for (auto* xbase : *_game->getSavedGame()->getBases())
	{
		int count = 0, countTransit = 0, dead = 0, deadTransit = 0;
		if (soldier)
		{
			for (auto* s : *xbase->getSoldiers())
			{
				if (s->getRules() == soldier) ++count;
			}
		}
		if (item)
		{
			count += xbase->getStorageItems()->getItem(item);
		}
		if (corpse)
		{
			dead = xbase->getStorageItems()->getItem(corpse);
		}
		for (auto* t : *xbase->getTransfers())
		{
			if (soldier && t->getType() == TRANSFER_SOLDIER && t->getSoldier()->getRules() == soldier)
			{
				++countTransit;
			}
			else if (t->getType() == TRANSFER_ITEM && item && t->getItems() == item)
			{
				countTransit += t->getQuantity();
			}
			else if (t->getType() == TRANSFER_ITEM && corpse && t->getItems() == corpse)
			{
				deadTransit += t->getQuantity();
			}
		}
		std::string dst = corpse ? format(dead, deadTransit) : std::string();
		_lstLocations->addRow(3, xbase->getName().c_str(), format(count, countTransit).c_str(), dst.c_str());
	}

	if (battle)
	{
		applyBattlescapeTheme("itemLocations");
	}
}

void UnitLocationsState::btnOkClick(Action *)
{
	_game->popState();
}

}
