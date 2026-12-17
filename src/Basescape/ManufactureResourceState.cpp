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
#include "ManufactureResourceState.h"
#include "TransferItemsState.h"
#include "PurchaseState.h"
#include "NewManufactureListState.h"
#include "ManufactureStartState.h"
#include "../Engine/Action.h"
#include "../Engine/Game.h"
#include "../Engine/LocalizedText.h"
#include "../Engine/Options.h"
#include "../Interface/TextButton.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextList.h"
#include "../Mod/Mod.h"
#include "../Mod/RuleItem.h"
#include "../Mod/RuleManufacture.h"
#include "../Mod/RuleCountry.h"
#include "../Savegame/Base.h"
#include "../Savegame/Country.h"
#include "../Savegame/ItemContainer.h"
#include "../Savegame/SavedGame.h"
#include "../Savegame/Transfer.h"
#include <sstream>
#include <map>

namespace OpenXcom
{

ManufactureResourceState::ManufactureResourceState(Base *base, const RuleItem *selectedItem, int missingQty) : _base(base), _item(selectedItem), _missingQty(missingQty)
{
	_screen = false;

	bool buyable = canBuyItem();
	findManufactureRecipes();
	bool manufacturable = !_matchingRecipes.empty();

	_window = new Window(this, 222, 144, 49, 32);
	_txtTitle = new Text(200, 9, 59, 42);
	_txtBase = new Text(98, 9, 59, 56);
	_txtQuantity = new Text(98, 9, 159, 56);
	_lstLocations = new TextList(186, 64, 57, 70);

	if (buyable && manufacturable)
	{
		_btnBuy = new TextButton(66, 16, 57, 150);
		_btnManufacture = new TextButton(66, 16, 127, 150);
		_btnOk = new TextButton(66, 16, 197, 150);
	}
	else if (buyable || manufacturable)
	{
		_btnBuy = new TextButton(94, 16, 61, 150);
		_btnManufacture = new TextButton(94, 16, 61, 150);
		_btnOk = new TextButton(94, 16, 165, 150);
	}
	else
	{
		_btnBuy = new TextButton(94, 16, 61, 150);
		_btnManufacture = new TextButton(94, 16, 61, 150);
		_btnOk = new TextButton(100, 16, 110, 150);
	}

	setInterface("itemLocations");

	add(_window, "window", "itemLocations");
	add(_txtTitle, "text", "itemLocations");
	add(_txtBase, "text", "itemLocations");
	add(_txtQuantity, "text", "itemLocations");
	add(_btnBuy, "button", "itemLocations");
	add(_btnManufacture, "button", "itemLocations");
	add(_btnOk, "button", "itemLocations");
	add(_lstLocations, "list", "itemLocations");

	centerAllSurfaces();

	setWindowBackground(_window, "itemLocations");

	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(tr("STR_TOPIC").arg(tr(_item->getType())));

	_txtBase->setText(tr("STR_BASE"));
	_txtQuantity->setText(tr("STR_QUANTITY_UC"));

	_btnBuy->setText(tr("STR_PURCHASE_RECRUIT"));
	_btnBuy->setVisible(buyable);
	_btnBuy->onMouseClick((ActionHandler)&ManufactureResourceState::btnBuyClick);

	_btnManufacture->setText(tr("STR_MANUFACTURE"));
	_btnManufacture->setVisible(manufacturable);
	_btnManufacture->onMouseClick((ActionHandler)&ManufactureResourceState::btnManufactureClick);

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&ManufactureResourceState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&ManufactureResourceState::btnOkClick, Options::keyCancel);

	_lstLocations->setColumns(3, 100, 40, 30);
	_lstLocations->setBackground(_window);
	_lstLocations->setMargin(2);
	_lstLocations->setSelectable(true);
	_lstLocations->onMouseClick((ActionHandler)&ManufactureResourceState::lstLocationsClick);

	updateList();
}

bool ManufactureResourceState::canBuyItem() const
{
	if (!_item || _item->getBuyCost() == 0)
	{
		return false;
	}
	if (!_game->getSavedGame()->isResearched(_item->getRequirements()))
	{
		return false;
	}
	if (!_game->getSavedGame()->isResearched(_item->getBuyRequirements()))
	{
		return false;
	}
	RuleBaseFacilityFunctions providedBaseFunc = _base->getProvidedBaseFunc({});
	if ((~providedBaseFunc & _item->getRequiresBuyBaseFunc()).any())
	{
		return false;
	}
	if (!_item->getRequiresBuyCountry().empty())
	{
		for (const auto* country : *_game->getSavedGame()->getCountries())
		{
			if (country->getPact() && country->getRules()->getType() == _item->getRequiresBuyCountry())
			{
				return false;
			}
		}
	}
	return true;
}

void ManufactureResourceState::updateList()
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

		if (xbase != _base && stored > 0)
		{
			_lstLocations->setRowColor(_bases.size() - 1, _lstLocations->getSecondaryColor());
		}
	}
}

void ManufactureResourceState::init()
{
	State::init();
	updateList();
}

void ManufactureResourceState::lstLocationsClick(Action *action)
{
	if (!_game->isLeftClick(action, true))
	{
		return;
	}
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

void ManufactureResourceState::btnBuyClick(Action *)
{
	if (_missingQty > 0)
	{
		std::map<const RuleItem*, int> missingMap;
		missingMap[_item] = _missingQty;
		_game->pushState(new PurchaseState(_base, nullptr, nullptr, missingMap));
	}
	else
	{
		_game->pushState(new PurchaseState(_base, nullptr, _item));
	}
}

void ManufactureResourceState::findManufactureRecipes()
{
	_matchingRecipes.clear();
	if (!_item) return;
	std::vector<RuleManufacture*> available;
	_game->getSavedGame()->getAvailableProductions(available, _game->getMod(), _base, MANU_FILTER_DEFAULT);
	for (auto* m : available)
	{
		bool match = (m->getName() == _item->getType());
		if (!match)
		{
			for (const auto& p : m->getProducedItems())
				if (p.first == _item) { match = true; break; }
		}
		if (match) _matchingRecipes.push_back(m);
	}
}

void ManufactureResourceState::btnManufactureClick(Action *)
{
	if (_matchingRecipes.size() == 1)
		_game->pushState(new ManufactureStartState(_base, _matchingRecipes[0]));
	else if (!_matchingRecipes.empty())
		_game->pushState(new NewManufactureListState(_base, nullptr, _item));
}

void ManufactureResourceState::btnOkClick(Action *)
{
	_game->popState();
}

}
