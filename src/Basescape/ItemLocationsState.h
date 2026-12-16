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
class RuleSoldier;

/**
 * Window which displays item locations (i.e. which base has how much).
 */
class ItemLocationsState : public State
{
private:
	Base *_base;
	const RuleItem *_item;
	Window *_window;
	Text *_txtTitle;
	Text *_txtBase, *_txtQuantity;
	TextList *_lstLocations;
	TextButton *_btnOk;
	SDLKey _holdKey;
	std::vector<Base*> _bases;

	void updateList();
public:
	/// Creates the ItemLocationsState state.
	/// holdKey: if set, the window closes as soon as this key is released.
	ItemLocationsState(const RuleItem* selectedItem, SDLKey holdKey = SDLK_UNKNOWN, Base *targetBase = nullptr);
	/// Cleans up the ItemLocationsState state
	~ItemLocationsState() = default;
	/// Updates the list when returning from transfer screen.
	void init() override;
	/// Closes the window when the hold-key is released.
	void think() override;
	/// Handler for clicking a base row to transfer items.
	void lstLocationsClick(Action* action);
	/// Handler for clicking the OK button.
	void btnOkClick(Action* action);
};

/**
 * Window which displays how many units of one kind each base has.
 * Shows either soldiers of one type, or an item (live unit) and optionally its corpses.
 */
class UnitLocationsState : public State
{
private:
	Window *_window;
	Text *_txtTitle;
	Text *_txtBase, *_txtQuantity, *_txtCorpses;
	TextList *_lstLocations;
	TextButton *_btnOk;
public:
	UnitLocationsState(const std::string &title, const RuleSoldier *soldier, const RuleItem *item, const RuleItem *corpse);
	~UnitLocationsState() = default;
	void btnOkClick(Action* action);
};
}
