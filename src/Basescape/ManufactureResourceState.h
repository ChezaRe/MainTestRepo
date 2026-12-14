#pragma once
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
#include "../Engine/State.h"
#include <vector>

namespace OpenXcom
{

class Window;
class Text;
class TextButton;
class TextList;
class Base;
class RuleItem;

/**
 * Window which displays item locations across bases, allows requesting a transfer
 * from another base, and provides a Purchase button if the item is buyable.
 */
class ManufactureResourceState : public State
{
private:
	Base *_base;
	const RuleItem *_item;
	int _missingQty;
	Window *_window;
	Text *_txtTitle;
	Text *_txtBase, *_txtQuantity;
	TextList *_lstLocations;
	TextButton *_btnBuy, *_btnOk;
	std::vector<Base*> _bases;

	bool canBuyItem() const;
	void updateList();
public:
	ManufactureResourceState(Base *base, const RuleItem *selectedItem, int missingQty = 0);
	~ManufactureResourceState() = default;
	void init() override;
	void lstLocationsClick(Action *action);
	void btnBuyClick(Action *action);
	void btnOkClick(Action *action);
};

}
