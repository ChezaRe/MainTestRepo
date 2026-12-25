#pragma once
/*
 * Copyright 2010-2015 OpenXcom Developers.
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
#include <map>
#include <string>

namespace OpenXcom
{

class Window;
class Text;
class TextButton;
class TextList;
class Base;
class RuleManufacture;
class Production;

/**
 * Window which displays manufacture dependencies tree.
 */
class ManufactureDependenciesTreeState : public State
{
private:
	Window *_window;
	Text *_txtTitle;
	TextList *_lstTopics;
	TextButton *_btnOk, *_btnShowAll;
	std::string _selectedItem;
	bool _showAll;
	Base *_base;
	/// list row -> recipe that can be started in _base (only clickable rows)
	std::map<int, RuleManufacture*> _clickableRecipes;
	/// list row -> production of that recipe that already runs in _base (opens its settings)
	std::map<int, Production*> _clickableProductions;
	/// list row -> manufacture rule (for Ufopaedia lookup)
	std::map<int, RuleManufacture*> _rowRules;
	void initList();
	/// Marks the given list row as clickable if the recipe can be started in _base.
	void markRecipeRow(int row, const std::string &name);
public:
	/// Creates the ManufactureDependenciesTree state.
	ManufactureDependenciesTreeState(const std::string &selectedItem, Base *base = nullptr);
	/// Cleans up the ManufactureDependenciesTree state
	~ManufactureDependenciesTreeState();
	/// Initializes the state.
	void init() override;
	/// Handler for clicking the OK button.
	void btnOkClick(Action *action);
	/// Handler for clicking the [Show All] button.
	void btnShowAllClick(Action *action);
	/// Handler for clicking a recipe in the list.
	void lstTopicsClick(Action *action);
};
}
