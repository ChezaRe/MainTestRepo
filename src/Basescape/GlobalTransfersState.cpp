/*
 * Copyright 2010-2026 OpenXcom Developers.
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
#include "GlobalTransfersState.h"
#include <sstream>
#include "../Engine/Game.h"
#include "../Engine/Options.h"
#include "../Engine/LocalizedText.h"
#include "../Interface/TextButton.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextList.h"
#include "../Savegame/Base.h"
#include "../Savegame/SavedGame.h"
#include "../Savegame/Transfer.h"
#include "BasescapeState.h"

namespace OpenXcom
{

/**
 * Initializes all the elements in the GlobalTransfers screen.
 */
GlobalTransfersState::GlobalTransfersState(bool openedFromBasescape) : _openedFromBasescape(openedFromBasescape)
{
	// Create objects
	_window = new Window(this, 320, 200, 0, 0);
	_btnOk = new TextButton(304, 16, 8, 176);
	_txtTitle = new Text(310, 17, 5, 8);
	_txtTotalTransfers = new Text(150, 9, 8, 28);
	_txtActiveBases = new Text(150, 9, 160, 28);
	_txtItem = new Text(118, 9, 10, 48);
	_txtQuantity = new Text(54, 9, 128, 48);
	_txtTimeLeft = new Text(114, 9, 184, 48);
	_lstTransfers = new TextList(288, 104, 8, 62);

	// Set palette (reuse globalManufactureMenu interface definition)
	setInterface("globalManufactureMenu");

	add(_window, "window", "globalManufactureMenu");
	add(_btnOk, "button", "globalManufactureMenu");
	add(_txtTitle, "text1", "globalManufactureMenu");
	add(_txtTotalTransfers, "text1", "globalManufactureMenu");
	add(_txtActiveBases, "text1", "globalManufactureMenu");
	add(_txtItem, "text2", "globalManufactureMenu");
	add(_txtQuantity, "text2", "globalManufactureMenu");
	add(_txtTimeLeft, "text2", "globalManufactureMenu");
	add(_lstTransfers, "list", "globalManufactureMenu");

	centerAllSurfaces();

	// Set up objects
	setWindowBackground(_window, "globalManufactureMenu");

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&GlobalTransfersState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&GlobalTransfersState::btnOkClick, Options::keyCancel);

	_txtTitle->setBig();
	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(tr("STR_TRANSFERS_OVERVIEW"));

	_txtItem->setText(tr("STR_ITEM"));

	_txtQuantity->setText(tr("STR_QUANTITY"));
	_txtQuantity->setAlign(ALIGN_RIGHT);

	_txtTimeLeft->setText(tr("STR_ARRIVAL_TIME_HOURS"));
	_txtTimeLeft->setAlign(ALIGN_RIGHT);

	_lstTransfers->setColumns(3, 120, 56, 106);
	_lstTransfers->setAlign(ALIGN_RIGHT);
	_lstTransfers->setAlign(ALIGN_LEFT, 0);
	_lstTransfers->setSelectable(true);
	_lstTransfers->setBackground(_window);
	_lstTransfers->setMargin(2);
	_lstTransfers->setWordWrap(true);
	_lstTransfers->onMouseClick((ActionHandler)&GlobalTransfersState::onSelectBase, SDL_BUTTON_LEFT);
}

/**
 *
 */
GlobalTransfersState::~GlobalTransfersState()
{
}

/**
 * Returns to the previous screen.
 * @param action Pointer to an action.
 */
void GlobalTransfersState::btnOkClick(Action *)
{
	_game->popState();
}

/**
 * Opens the selected base screen when clicking a row.
 * @param action Pointer to an action.
 */
void GlobalTransfersState::onSelectBase(Action *)
{
	size_t row = _lstTransfers->getSelectedRow();
	if (row >= _bases.size())
		return;

	Base *base = _bases[row];
	if (base)
	{
		_game->popState();
		if (!_openedFromBasescape)
		{
			_game->pushState(new BasescapeState(base, 0));
		}
	}
}

/**
 * Updates the transfers list after returning from other screens.
 */
void GlobalTransfersState::init()
{
	State::init();
	fillTransfersList();
}

/**
 * Fills the list with incoming Transfers from all bases.
 */
void GlobalTransfersState::fillTransfersList()
{
	_bases.clear();
	_lstTransfers->clearList();

	int totalTransfers = 0;
	int activeBases = 0;

	for (Base *xbase : *_game->getSavedGame()->getBases())
	{
		auto *transfers = xbase->getTransfers();
		std::string baseName = xbase->getName(_game->getLanguage());
		_lstTransfers->addRow(3, baseName.c_str(), "", "");
		_lstTransfers->setRowColor(_lstTransfers->getLastRowIndex(), _lstTransfers->getSecondaryColor());
		_bases.push_back(xbase);

		if (transfers->empty())
		{
			_lstTransfers->addRow(3, tr("STR_NONE").c_str(), "", "");
			_bases.push_back(xbase);
		}
		else
		{
			activeBases++;
			for (const auto *transfer : *transfers)
			{
				std::ostringstream ssQty;
				ssQty << transfer->getQuantity();

				std::ostringstream ssHours;
				ssHours << tr("STR_HOUR_SHORT").arg(transfer->getHours());

				_lstTransfers->addRow(3, transfer->getName(_game->getLanguage()).c_str(), ssQty.str().c_str(), ssHours.str().c_str());
				_bases.push_back(xbase);
				totalTransfers++;
			}
		}
	}

	_txtTotalTransfers->setText(tr("STR_TRANSFERS_IN_TRANSIT").arg(totalTransfers));
	_txtActiveBases->setText(tr("STR_DESTINATION_BASES").arg(activeBases));
}

}
