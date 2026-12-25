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
#include <algorithm>
#include "BuildFacilitiesState.h"
#include "../Engine/Action.h"
#include "../Engine/Game.h"
#include "../Mod/Mod.h"
#include "../Engine/LocalizedText.h"
#include "../Engine/Options.h"
#include "../Interface/TextButton.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextList.h"
#include "../Interface/TextEdit.h"
#include "../Engine/Unicode.h"
#include "../Mod/RuleBaseFacility.h"
#include "../Savegame/SavedGame.h"
#include "../Savegame/Base.h"
#include "PlaceFacilityState.h"
#include "../Ufopaedia/Ufopaedia.h"

namespace OpenXcom
{

/**
 * Initializes all the elements in the Build Facilities window.
 * @param game Pointer to the core game.
 * @param base Pointer to the base to get info from.
 * @param state Pointer to the base state to refresh.
 */
BuildFacilitiesState::BuildFacilitiesState(Base *base, State *state) : _base(base), _state(state), _lstScroll(0)
{
	_screen = false;

	// Create objects
	_window = new Window(this, 128, 160, 192, 40, POPUP_VERTICAL);
	_btnOk = new TextButton(112, 16, 200, 176);
	_lstFacilities = new TextList(104, 104, 200, 64);
	_txtTitle = new Text(118, 17, 197, 48);
	_btnQuickSearch = new TextEdit(this, 112, 9, 200, 52);

	// Set palette
	setInterface("selectFacility");

	add(_window, "window", "selectFacility");
	add(_btnOk, "button", "selectFacility");
	add(_txtTitle, "text", "selectFacility");
	add(_lstFacilities, "list", "selectFacility");
	add(_btnQuickSearch, "button", "selectFacility");

	centerAllSurfaces();

	// Set up objects
	setWindowBackground(_window, "selectFacility");

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&BuildFacilitiesState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&BuildFacilitiesState::btnOkClick, Options::keyCancel);

	_txtTitle->setBig();
	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(tr("STR_INSTALLATION"));

	_lstFacilities->setColumns(1, 104);
	_lstFacilities->setSelectable(true);
	_lstFacilities->setBackground(_window);
	_lstFacilities->setMargin(2);
	_lstFacilities->setWordWrap(true);
	_lstFacilities->setScrolling(true, 0);
	_lstFacilities->onMouseClick((ActionHandler)&BuildFacilitiesState::lstFacilitiesClick);
	_lstFacilities->onMouseClick((ActionHandler)&BuildFacilitiesState::lstFacilitiesClick, SDL_BUTTON_MIDDLE);

	// the search box takes the place of the title
	_btnQuickSearch->setText(""); // redraw
	_btnQuickSearch->onEnter((ActionHandler)&BuildFacilitiesState::btnQuickSearchApply);
	_btnQuickSearch->setVisible(Options::oxceQuickSearchButton);
	_txtTitle->setVisible(!Options::oxceQuickSearchButton);

	_btnOk->onKeyboardRelease((ActionHandler)&BuildFacilitiesState::btnQuickSearchToggle, Options::keyToggleQuickSearch);
}

/**
 *
 */
BuildFacilitiesState::~BuildFacilitiesState()
{

}

/**
 * Populates the build list from the current "available" facilities.
 */
void BuildFacilitiesState::populateBuildList()
{
	_facilities.clear();
	_disabledFacilities.clear();
	_lstFacilities->clearList();

	auto providedBaseFunc = _base->getProvidedBaseFunc({});
	auto forbiddenBaseFunc = _base->getForbiddenBaseFunc({});
	auto futureBaseFunc = _base->getFutureBaseFunc({});

	std::string searchString = _btnQuickSearch->getText();
	Unicode::upperCase(searchString);

	for (auto& facilityType : _game->getMod()->getBaseFacilitiesList())
	{
		RuleBaseFacility *rule = _game->getMod()->getBaseFacility(facilityType);
		if (!rule->isAllowedForBaseType(_base->isFakeUnderwater()))
		{
			continue;
		}
		if ((rule->isLift() && !rule->isUpgradeOnly())
			|| !_game->getSavedGame()->isResearched(rule->getRequirements()))
		{
			continue;
		}
		if (!searchString.empty())
		{
			std::string facilityName = tr(rule->getType());
			Unicode::upperCase(facilityName);
			if (facilityName.find(searchString) == std::string::npos)
			{
				continue;
			}
		}
		if (_base->isMaxAllowedLimitReached(rule))
		{
			_disabledFacilities.push_back(rule);
			continue;
		}
		auto req = rule->getRequireBaseFunc();
		auto forb = rule->getForbiddenBaseFunc();
		auto prov = rule->getProvidedBaseFunc();
		if ((~providedBaseFunc & req).any())
		{
			_disabledFacilities.push_back(rule);
			continue;
		}

		// do not check requirements for bulding that can overbuild others, correct check will be done when you will try to place it somewhere
		if (rule->getBuildOverFacilities().empty())
		{
			if ((forbiddenBaseFunc & prov).any())
			{
				_disabledFacilities.push_back(rule);
				continue;
			}
			if ((futureBaseFunc & forb).any())
			{
				_disabledFacilities.push_back(rule);
				continue;
			}
		}
		// but we can still check at least the inherent base funcs (of the base country/region)
		else
		{
			if ((_base->getInherentForbiddenBaseFunc() & prov).any())
			{
				_disabledFacilities.push_back(rule);
				continue;
			}
			if ((_base->getInherentFutureBaseFunc() & forb).any())
			{
				_disabledFacilities.push_back(rule);
				continue;
			}
		}
		_facilities.push_back(rule);
	}

	int row = 0;
	for (const auto* facRule : _facilities)
	{
		_lstFacilities->addRow(1, tr(facRule->getType()).c_str());
		++row;
	}

	if (!_disabledFacilities.empty())
	{
		Uint8 disabledColor = _lstFacilities->getSecondaryColor();
		for (const auto* facRule : _disabledFacilities)
		{
			_lstFacilities->addRow(1, tr(facRule->getType()).c_str());
			_lstFacilities->setRowColor(row, disabledColor);
			++row;
		}
	}

	if (_lstScroll > 0)
	{
		_lstFacilities->scrollTo(_lstScroll);
		_lstScroll = 0;
	}
}

/**
 * The player can change the selected base
 * or change info on other screens.
 */
void BuildFacilitiesState::init()
{
	_state->init();
	State::init();

	populateBuildList();
}

/**
 * Shows or hides the quick search.
 * @param action Pointer to an action.
 */
void BuildFacilitiesState::btnQuickSearchToggle(Action *action)
{
	if (_btnQuickSearch->getVisible())
	{
		_btnQuickSearch->setText("");
		_btnQuickSearch->setVisible(false);
		_txtTitle->setVisible(true);
		btnQuickSearchApply(action);
	}
	else
	{
		_txtTitle->setVisible(false);
		_btnQuickSearch->setVisible(true);
		_btnQuickSearch->setFocus(true);
	}
}

/**
 * Filters the build list.
 * @param action Pointer to an action.
 */
void BuildFacilitiesState::btnQuickSearchApply(Action *)
{
	_lstScroll = 0;
	populateBuildList();
}

/**
 * Returns to the previous screen.
 * @param action Pointer to an action.
 */
void BuildFacilitiesState::btnOkClick(Action *)
{
	_game->popState();
}

/**
 * Places the selected facility.
 * @param action Pointer to an action.
 */
void BuildFacilitiesState::lstFacilitiesClick(Action *action)
{
	auto index = _lstFacilities->getSelectedRow();
	_lstScroll = _lstFacilities->getScroll();

	if (action->getDetails()->button.button == SDL_BUTTON_MIDDLE)
	{
		std::string tmp = (index >= _facilities.size()) ? _disabledFacilities[index - _facilities.size()]->getUfopediaType() : _facilities[index]->getUfopediaType();
		Ufopaedia::openArticle(_game, tmp);
		return;
	}

	if (index >= _facilities.size())
	{
		return;
	}
	_game->pushState(new PlaceFacilityState(_base, _facilities[index]));
}

}
