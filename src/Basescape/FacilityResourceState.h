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
 * along with OpenXcom.  If not, see <http://gnu.org>.
 */
#include "../Engine/State.h"
#include <vector>
#include <utility>
#include <map>
#include <string>

namespace OpenXcom
{

class Base;
class RuleBaseFacility;
class RuleItem;
class Window;
class Text;
class TextButton;
class TextList;

/**
 * Window shown when trying to build a facility without enough required items.
 * Allows clicking on any resource to open ManufactureResourceState for transfers or purchases.
 */
class FacilityResourceState : public State
{
private:
	Base *_base;
	const RuleBaseFacility *_rule;
	std::map<const std::string, int> _refundItems;

	Window *_window;
	Text *_txtTitle, *_txtItemNameColumn, *_txtUnitRequiredColumn, *_txtUnitAvailableColumn;
	TextList *_lstRequiredItems;
	TextButton *_btnOk;

	std::vector<std::pair<const RuleItem*, int>> _rowItems;

	void updateRequiredItems();
public:
	FacilityResourceState(Base *base, const RuleBaseFacility *rule, const std::map<const std::string, int> &refundItems);
	~FacilityResourceState() = default;
	void init() override;
	void lstRequiredItemsClick(Action *action);
	void btnOkClick(Action *action);
};

}
