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
 * along with OpenXcom.  If not, see <http://gnu.org>.
 */
#include "FacilityResourceState.h"
#include "ManufactureResourceState.h"
#include "../Engine/Action.h"
#include "../Engine/Game.h"
#include "../Engine/LocalizedText.h"
#include "../Engine/Options.h"
#include "../Interface/TextButton.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextList.h"
#include "../Mod/Mod.h"
#include "../Mod/RuleBaseFacility.h"
#include "../Mod/RuleInterface.h"
#include "../Mod/RuleItem.h"
#include "../Savegame/Base.h"
#include "../Savegame/ItemContainer.h"
#include <algorithm>
#include <sstream>

namespace OpenXcom
{

FacilityResourceState::FacilityResourceState(Base *base, const RuleBaseFacility *rule, const std::map<const std::string, int> &refundItems)
	: _base(base), _rule(rule), _refundItems(refundItems)
{
	_screen = false;

	_window = new Window(this, 320, 140, 0, 30);
	_txtTitle = new Text(300, 17, 10, 40);
	_txtItemNameColumn = new Text(130, 16, 24, 62);
	_txtUnitRequiredColumn = new Text(65, 16, 164, 62);
	_txtUnitAvailableColumn = new Text(65, 16, 234, 62);
	_lstRequiredItems = new TextList(272, 56, 24, 80);
	_btnOk = new TextButton(120, 16, 100, 144);

	setInterface("allocateManufacture");

	add(_window, "window", "allocateManufacture");
	add(_txtTitle, "text", "allocateManufacture");
	add(_txtItemNameColumn, "text", "allocateManufacture");
	add(_txtUnitRequiredColumn, "text", "allocateManufacture");
	add(_txtUnitAvailableColumn, "text", "allocateManufacture");
	add(_lstRequiredItems, "list", "allocateManufacture");
	add(_btnOk, "button", "allocateManufacture");

	centerAllSurfaces();

	setWindowBackground(_window, "allocateManufacture");

	_txtTitle->setText(tr(_rule->getType()));
	_txtTitle->setBig();
	_txtTitle->setAlign(ALIGN_CENTER);

	_txtItemNameColumn->setText(tr("STR_ITEM_REQUIRED"));
	_txtItemNameColumn->setWordWrap(true);

	_txtUnitRequiredColumn->setText(tr("STR_UNITS_REQUIRED"));
	_txtUnitRequiredColumn->setWordWrap(true);

	_txtUnitAvailableColumn->setText(tr("STR_UNITS_AVAILABLE"));
	_txtUnitAvailableColumn->setWordWrap(true);

	_lstRequiredItems->setColumns(3, 140, 70, 62);
	_lstRequiredItems->setBackground(_window);
	_lstRequiredItems->setSelectable(true);
	_lstRequiredItems->onMouseClick((ActionHandler)&FacilityResourceState::lstRequiredItemsClick);

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&FacilityResourceState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&FacilityResourceState::btnOkClick, Options::keyCancel);
	_btnOk->onKeyboardPress((ActionHandler)&FacilityResourceState::btnOkClick, Options::keyOk);

	updateRequiredItems();
}

void FacilityResourceState::init()
{
	State::init();
	updateRequiredItems();
}

void FacilityResourceState::updateRequiredItems()
{
	_lstRequiredItems->clearList();
	_rowItems.clear();

	Uint8 enoughColor = _game->getMod()->getInterface("allocateManufacture")->getElement("list")->color;
	Uint8 missingColor = _game->getMod()->getInterface("allocateManufacture")->getElement("list")->color2;

	int row = 0;
	for (const auto& [itemName, itemCosts] : _rule->getBuildCostItems())
	{
		const RuleItem *itemRule = _game->getMod()->getItem(itemName, false);
		if (!itemRule)
		{
			continue;
		}

		int refund = 0;
		auto itRefund = _refundItems.find(itemName);
		if (itRefund != _refundItems.end())
		{
			refund = itRefund->second;
		}

		int required = std::max(0, itemCosts.first - refund);
		if (required == 0)
		{
			continue;
		}

		int available = _base->getStorageItems()->getItem(itemRule);
		int missingQty = std::max(0, required - available);
		bool enough = (available >= required);

		std::ostringstream s1, s2;
		s1 << required;
		s2 << available;

		_lstRequiredItems->addRow(3, tr(itemName).c_str(), s1.str().c_str(), s2.str().c_str());
		_rowItems.push_back({ itemRule, missingQty });
		_lstRequiredItems->setRowColor(row, enough ? enoughColor : missingColor);
		row++;
	}
}

void FacilityResourceState::lstRequiredItemsClick(Action *action)
{
	if (!_game->isLeftClick(action, true))
	{
		return;
	}
	size_t sel = _lstRequiredItems->getSelectedRow();
	if (sel < _rowItems.size() && _rowItems[sel].first != nullptr)
	{
		_game->pushState(new ManufactureResourceState(_base, _rowItems[sel].first, _rowItems[sel].second));
	}
}

void FacilityResourceState::btnOkClick(Action *)
{
	_game->popState();
}

}
