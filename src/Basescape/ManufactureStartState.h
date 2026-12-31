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
#include <utility>

namespace OpenXcom
{

class Base;
class RuleManufacture;
class Window;
class TextButton;
class Text;
class TextList;
class RuleItem;
class RuleCraft;

/**
 * Screen which displays needed elements to start productions (items/required workshop state/cost to build a unit, ...).
 */
class ManufactureStartState : public State
{
private:
	Base *_base;
	RuleManufacture *_item;
	bool _autoClose = false;
	Window *_window;
	TextButton *_btnCancel, *_btnStart;
	Text *_txtTitle, *_txtManHour, *_txtCost, *_txtWorkSpace, *_txtRequiredItemsTitle, *_txtItemNameColumn, *_txtUnitRequiredColumn, *_txtUnitAvailableColumn;
	TextList *_lstRequiredItems;
	struct RowInfo { const RuleItem *item; const RuleCraft *craft; int missing; bool reqRes; };
	std::vector<RowInfo> _rowItems;
	void updateRequiredItems();
public:
	void setAutoClose(bool autoClose) { _autoClose = autoClose; }
	/// Creates the State.
	ManufactureStartState(Base *base, RuleManufacture *item);
	void init() override;
	void lstRequiredItemsClick(Action *action);
	void txtTitleClick(Action *action);
	/// Handler for the Cancel button.
	void btnCancelClick(Action *action);
	/// Handler for the start button.
	void btnStartClick(Action *action);
	/// Handler for switching bases via number keys.
	void handleKeyPress(Action *action);
};

}
