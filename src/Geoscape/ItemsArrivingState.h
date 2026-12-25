#pragma once
/*
 * Copyright 2010-2016 OpenXcom Developers.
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
#include <string>

namespace OpenXcom
{

class TextButton;
class Window;
class Text;
class TextList;
class GeoscapeState;
class Base;
class RuleItem;

/**
 * Items Arriving window that displays all
 * the items that have arrived at bases.
 */
class ItemsArrivingState : public State
{
private:
	GeoscapeState *_state;
	Base *_base;
	TextButton *_btnOk, *_btnGotoBase;
	Window *_window;
	Text *_txtTitle, *_txtItem, *_txtQuantity, *_txtDestination;
	TextList *_lstTransfers;
	struct ArrivingRow
	{
		const RuleItem *item;
		Base *base;
		std::string name;
		int qty;
		int initialQty;
		int storageSnapshot;
	};
	std::vector<ArrivingRow> _rows;
	void syncWithStorage();
public:
	/// Creates the ItemsArriving state.
	ItemsArrivingState(GeoscapeState *state);
	/// Cleans up the ItemsArriving state.
	~ItemsArrivingState();
	/// Updates list when returning from sub-screens.
	void init() override;
	/// Handler for clicking the OK button.
	void btnOkClick(Action *action);
	/// Handler for clicking the Go To Base button.
	void btnGotoBaseClick(Action *action);
	/// Handler for clicking the transfer list.
	void lstTransfersClick(Action *action);
	/// Handler for middle-clicking the transfer list.
	void lstTransfersMiddleClick(Action *action);
	void lstTransfersHoldKey(Action *action);
};

}
