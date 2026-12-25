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
#include "ManufactureState.h"
#include <sstream>
#include "../Engine/Action.h"
#include "../Engine/Game.h"
#include "../Mod/Mod.h"
#include "../Engine/LocalizedText.h"
#include "../Engine/Options.h"
#include "../Engine/Unicode.h"
#include "../Interface/TextButton.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextList.h"
#include "../Savegame/Base.h"
#include "../Savegame/SavedGame.h"
#include "../Mod/RuleManufacture.h"
#include "../Savegame/Production.h"
#include "NewManufactureListState.h"
#include "GlobalManufactureState.h"
#include "ManufactureInfoState.h"
#include "TechTreeViewerState.h"
#include "../Ufopaedia/Ufopaedia.h"
#include <algorithm>

namespace OpenXcom
{

/**
 * Initializes all the elements in the Manufacture screen.
 * @param game Pointer to the core game.
 * @param base Pointer to the base to get info from.
 */
ManufactureState::ManufactureState(Base *base) : _base(base)
{
	// Create objects
	_window = new Window(this, 320, 200, 0, 0);
	_btnNew = new TextButton(148, 16, 8, 176);
	_btnOk = new TextButton(148, 16, 164, 176);
	_txtTitle = new Text(310, 17, 5, 8);
	_txtAvailable = new Text(150, 9, 8, 24);
	_txtAllocated = new Text(150, 9, 160, 24);
	_txtSpace = new Text(150, 9, 8, 34);
	_txtFunds = new Text(150, 9, 160, 34);
	_txtItem = new Text(80, 9, 10, 52);
	_txtEngineers = new Text(56, 18, 112, 44);
	_txtProduced = new Text(56, 18, 168, 44);
	_txtCost = new Text(44, 27, 222, 44);
	_txtTimeLeft = new Text(60, 27, 260, 44);
	_lstManufacture = new TextList(288, 88, 8, 80);

	// Set palette
	setInterface("manufactureMenu");

	add(_window, "window", "manufactureMenu");
	add(_btnNew, "button", "manufactureMenu");
	add(_btnOk, "button", "manufactureMenu");
	add(_txtTitle, "text1", "manufactureMenu");
	add(_txtAvailable, "text1", "manufactureMenu");
	add(_txtAllocated, "text1", "manufactureMenu");
	add(_txtSpace, "text1", "manufactureMenu");
	add(_txtFunds, "text1", "manufactureMenu");
	add(_txtItem, "text2", "manufactureMenu");
	add(_txtEngineers, "text2", "manufactureMenu");
	add(_txtProduced, "text2", "manufactureMenu");
	add(_txtCost, "text2", "manufactureMenu");
	add(_txtTimeLeft, "text2", "manufactureMenu");
	add(_lstManufacture, "list", "manufactureMenu");

	centerAllSurfaces();

	// Set up objects
	setWindowBackground(_window, "manufactureMenu");

	_btnNew->setText(tr("STR_NEW_PRODUCTION"));
	_btnNew->onMouseClick((ActionHandler)&ManufactureState::btnNewProductionClick);
	_btnNew->onKeyboardPress((ActionHandler)&ManufactureState::btnNewProductionClick, Options::keyToggleQuickSearch);
	_btnNew->onKeyboardPress((ActionHandler)&ManufactureState::onCurrentGlobalProductionClick, Options::keyGeoGlobalProduction);

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&ManufactureState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&ManufactureState::btnOkClick, Options::keyCancel);
	_btnOk->onKeyboardPress((ActionHandler)&ManufactureState::handleKeyPress);

	_txtTitle->setBig();
	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(tr("STR_CURRENT_PRODUCTION"));

	_txtItem->setText(tr("STR_ITEM"));

	_txtEngineers->setText(tr("STR_ENGINEERS__ALLOCATED"));
	_txtEngineers->setWordWrap(true);

	_txtProduced->setText(tr("STR_UNITS_PRODUCED"));
	_txtProduced->setWordWrap(true);

	_txtCost->setText(tr("STR_COST__PER__UNIT"));
	_txtCost->setWordWrap(true);

	_txtTimeLeft->setText(tr("STR_DAYS_HOURS_LEFT"));
	_txtTimeLeft->setWordWrap(true);

	if (Options::oxceBaseManufactureReorder)
	{
		_lstManufacture->setArrowColumn(230, ARROW_VERTICAL);
		_lstManufacture->setColumns(6, 108, 16, 48, 48, 18, 42);
	}
	else
	{
		_lstManufacture->setColumns(5, 114, 16, 52, 56, 48);
	}
	_lstManufacture->setAlign(ALIGN_RIGHT);
	_lstManufacture->setAlign(ALIGN_LEFT, 0);
	if (Options::oxceBaseManufactureReorder)
	{
		_lstManufacture->setAlign(ALIGN_RIGHT, 5);
	}
	_lstManufacture->setSelectable(true);
	_lstManufacture->setBackground(_window);
	_lstManufacture->setMargin(2);
	_lstManufacture->setWordWrap(true);
	if (Options::oxceBaseManufactureReorder)
	{
		_lstManufacture->onLeftArrowClick((ActionHandler)&ManufactureState::lstManufactureLeftArrowClick);
		_lstManufacture->onRightArrowClick((ActionHandler)&ManufactureState::lstManufactureRightArrowClick);
	}
	_lstManufacture->onMouseClick((ActionHandler)&ManufactureState::lstManufactureClickLeft, SDL_BUTTON_LEFT);
	_lstManufacture->onMouseClick((ActionHandler)&ManufactureState::lstManufactureClickMiddle, SDL_BUTTON_MIDDLE);
	_lstManufacture->onMousePress((ActionHandler)&ManufactureState::lstManufactureMousePress);
}

/**
 *
 */
ManufactureState::~ManufactureState()
{

}

/**
 * Updates the production list
 * after going to other screens.
 */
void ManufactureState::init()
{
	State::init();
	fillProductionList(0);

	if (Options::oxceManufactureScrollSpeed > 0 || Options::oxceManufactureScrollSpeedWithCtrl > 0)
	{
		// 140 +/- 20
		_lstManufacture->setNoScrollArea(_txtAllocated->getX() - 40, _txtAllocated->getX());
	}
	else
	{
		_lstManufacture->setNoScrollArea(0, 0);
	}
}

/**
 * Returns to the previous screen.
 * @param action Pointer to an action.
 */
void ManufactureState::btnOkClick(Action *)
{
	_game->popState();
}

/**
 * Opens the Global Production UI.
 * @param action Pointer to an action.
 */
void ManufactureState::onCurrentGlobalProductionClick(Action *)
{
	_game->pushState(new GlobalManufactureState(true));
}

/**
 * Opens the screen with the list of possible productions.
 * @param action Pointer to an action.
 */
void ManufactureState::btnNewProductionClick(Action *)
{
	_game->pushState(new NewManufactureListState(_base));
}

/**
 * Fills the list of base productions.
 */
void ManufactureState::fillProductionList(size_t scrl)
{
	if (_base && _game->getSavedGame()->getBases()->size() > 1)
	{
		_txtTitle->setText(std::string(tr("STR_CURRENT_PRODUCTION").c_str()) + " (" + _base->getName() + ")");
	}
	else
	{
		_txtTitle->setText(tr("STR_CURRENT_PRODUCTION"));
	}
	_lstManufacture->clearList();
	for (const auto* prod : _base->getProductions())
	{
		std::ostringstream s1;
		s1 << prod->getAssignedEngineers();
		std::ostringstream s2;
		s2 << prod->getAmountProduced() << "/";
		if (prod->getInfiniteAmount()) s2 << "∞";
		else s2 << prod->getAmountTotal();
		if (prod->getSellItems()) s2 << " $";
		std::ostringstream s3;
		s3 << Unicode::formatFunding(prod->getRules()->getManufactureCost());
		std::ostringstream s4;
		if (prod->getInfiniteAmount())
		{
			s4 << "∞";
		}
		else if (prod->getAssignedEngineers() > 0)
		{
			int timeLeft = prod->getAmountTotal() * prod->getRules()->getManufactureTime() - prod->getTimeSpent();
			int numEffectiveEngineers = prod->getAssignedEngineers();
			// ensure we round up since it takes an entire hour to manufacture any part of that hour's capacity
			int hoursLeft = (timeLeft + numEffectiveEngineers - 1) / numEffectiveEngineers;
			int daysLeft = hoursLeft / 24;
			int hours = hoursLeft % 24;
			s4 << daysLeft << "/" << hours;
		}
		else
		{

			s4 << "-";
		}
		if (Options::oxceBaseManufactureReorder)
		{
			_lstManufacture->addRow(6, tr(prod->getRules()->getName()).c_str(), s1.str().c_str(), s2.str().c_str(), s3.str().c_str(), "", s4.str().c_str());
		}
		else
		{
			_lstManufacture->addRow(5, tr(prod->getRules()->getName()).c_str(), s1.str().c_str(), s2.str().c_str(), s3.str().c_str(), s4.str().c_str());
		}
	}
	_txtAvailable->setText(tr("STR_ENGINEERS_AVAILABLE").arg(_base->getAvailableEngineers()));
	_txtAllocated->setText(tr("STR_ENGINEERS_ALLOCATED").arg(_base->getAllocatedEngineers()));
	_txtSpace->setText(tr("STR_WORKSHOP_SPACE_AVAILABLE").arg(_base->getFreeWorkshops()));
	_txtFunds->setText(tr("STR_CURRENT_FUNDS").arg(Unicode::formatFunding(_game->getSavedGame()->getFunds())));

	if (scrl)
		_lstManufacture->scrollTo(scrl);
}

/**
 * Opens the screen displaying production settings.
 * @param action Pointer to an action.
 */
void ManufactureState::lstManufactureClickLeft(Action *action)
{
	double mx = action->getAbsoluteXMouse();
	if (mx >= _lstManufacture->getArrowsLeftEdge() && mx < _lstManufacture->getArrowsRightEdge())
	{
		return;
	}
	const std::vector<Production*> productions(_base->getProductions());
	size_t sel = _lstManufacture->getSelectedRow();
	if (sel >= productions.size()) return;
	_game->pushState(new ManufactureInfoState(_base, productions[sel]));
}

/**
* Opens the TechTreeViewer for the corresponding topic.
* @param action Pointer to an action.
*/
void ManufactureState::lstManufactureClickMiddle(Action *action)
{
	double mx = action->getAbsoluteXMouse();
	if (mx >= _lstManufacture->getArrowsLeftEdge() && mx < _lstManufacture->getArrowsRightEdge())
	{
		return;
	}
	const std::vector<Production*> productions(_base->getProductions());
	size_t sel = _lstManufacture->getSelectedRow();
	if (sel >= productions.size()) return;
	const RuleManufacture *selectedTopic = productions[sel]->getRules();
	if (_game->isCtrlPressed())
	{
		std::string articleId = selectedTopic->getName();
		Ufopaedia::openArticle(_game, articleId);
	}
	else
	{
		_game->pushState(new TechTreeViewerState(0, selectedTopic));
	}
}

/**
 * Handles the mouse-wheels.
 * @param action Pointer to an action.
 */
void ManufactureState::lstManufactureMousePress(Action *action)
{
	if (Options::oxceBaseManufactureReorder && Options::changeValueByMouseWheel != 0)
	{
		double mx = action->getAbsoluteXMouse();
		if (mx >= _lstManufacture->getArrowsLeftEdge() && mx <= _lstManufacture->getArrowsRightEdge())
		{
			unsigned int row = _lstManufacture->getSelectedRow();
			size_t numProductions = _base->getProductions().size();
			if (action->getDetails()->button.button == SDL_BUTTON_WHEELUP && row > 0)
			{
				moveProductionUp(action, row);
			}
			else if (action->getDetails()->button.button == SDL_BUTTON_WHEELDOWN && row + 1 < numProductions)
			{
				moveProductionDown(action, row);
			}
			return;
		}
	}

	if (!_lstManufacture->isInsideNoScrollArea(action->getAbsoluteXMouse()))
	{
		return;
	}

	int change = Options::oxceManufactureScrollSpeed;
	if (_game->isCtrlPressed())
		change = Options::oxceManufactureScrollSpeedWithCtrl;

	Production *selectedProject = _base->getProductions()[_lstManufacture->getSelectedRow()];
	if (action->getDetails()->button.button == SDL_BUTTON_WHEELUP)
	{
		Production *selectedProject = _base->getProductions()[_lstManufacture->getSelectedRow()];
		int availableWorkSpace = _base->getFreeWorkshops();
		if (selectedProject->isQueuedOnly())
		{
			// start counting the workshop space now
			availableWorkSpace -= selectedProject->getRules()->getRequiredSpace();
		}
		change = std::min(change, _base->getAvailableEngineers());
		change = std::min(change, availableWorkSpace);
		if (change > 0)
		{
			selectedProject->setAssignedEngineers(selectedProject->getAssignedEngineers() + change);
			_base->setEngineers(_base->getEngineers() - change);
			fillProductionList(_lstManufacture->getScroll());
		}
	}
	else if (action->getDetails()->button.button == SDL_BUTTON_WHEELDOWN)
	{
		change = std::min(change, selectedProject->getAssignedEngineers());
		if (change > 0)
		{
			selectedProject->setAssignedEngineers(selectedProject->getAssignedEngineers() - change);
			_base->setEngineers(_base->getEngineers() + change);
			fillProductionList(_lstManufacture->getScroll());
		}
	}
}


/**
 * Switches the active base when pressing base selection keys (1-8).
 * @param action Pointer to an action.
 */
void ManufactureState::lstManufactureLeftArrowClick(Action *action)
{
	unsigned int row = _lstManufacture->getSelectedRow();
	if (row > 0)
	{
		if (_game->isLeftClick(action, true)) moveProductionUp(action, row);
		else if (_game->isRightClick(action, true)) moveProductionUp(action, row, true);
	}
}

void ManufactureState::moveProductionUp(Action *action, unsigned int row, bool max)
{
	auto& productions = _base->getProductions();
	if (max)
	{
		auto* p = productions.at(row);
		productions.erase(productions.begin() + row);
		productions.insert(productions.begin(), p);
	}
	else
	{
		int swapLines = _lstManufacture->getNumTextLines(row - 1);
		std::swap(productions[row], productions[row - 1]);
		fillProductionList(_lstManufacture->getScroll());
		int targetY = _lstManufacture->getRowY(row - 1) + 4;
		if (targetY < _lstManufacture->getY())
		{
			_lstManufacture->scrollUp(false, false, swapLines);
			targetY = _lstManufacture->getRowY(row - 1) + 4;
		}
		_game->warpMouse(action->getLeftBlackBand() + action->getXMouse(), action->getTopBlackBand() + static_cast<Uint16>(targetY * action->getYScale()));
		return;
	}
	fillProductionList(_lstManufacture->getScroll());
}

void ManufactureState::lstManufactureRightArrowClick(Action *action)
{
	unsigned int row = _lstManufacture->getSelectedRow();
	size_t numProductions = _base->getProductions().size();
	if (0 < numProductions && row < numProductions - 1)
	{
		if (_game->isLeftClick(action, true)) moveProductionDown(action, row);
		else if (_game->isRightClick(action, true)) moveProductionDown(action, row, true);
	}
}

void ManufactureState::moveProductionDown(Action *action, unsigned int row, bool max)
{
	auto& productions = _base->getProductions();
	if (max)
	{
		auto* p = productions.at(row);
		productions.erase(productions.begin() + row);
		productions.insert(productions.end(), p);
	}
	else
	{
		int swapLines = _lstManufacture->getNumTextLines(row + 1);
		std::swap(productions[row], productions[row + 1]);
		fillProductionList(_lstManufacture->getScroll());
		int targetY = _lstManufacture->getRowY(row + 1) + 4;
		if (targetY + 4 > _lstManufacture->getY() + _lstManufacture->getHeight())
		{
			_lstManufacture->scrollDown(false, false, swapLines);
			targetY = _lstManufacture->getRowY(row + 1) + 4;
		}
		_game->warpMouse(action->getLeftBlackBand() + action->getXMouse(), action->getTopBlackBand() + static_cast<Uint16>(targetY * action->getYScale()));
		return;
	}
	fillProductionList(_lstManufacture->getScroll());
}

void ManufactureState::handleKeyPress(Action *action)
{
	if (action->getDetails()->type == SDL_KEYDOWN)
	{
		SDLKey baseKeys[] = {
			Options::keyBaseSelect1,
			Options::keyBaseSelect2,
			Options::keyBaseSelect3,
			Options::keyBaseSelect4,
			Options::keyBaseSelect5,
			Options::keyBaseSelect6,
			Options::keyBaseSelect7,
			Options::keyBaseSelect8
		};
		int key = action->getDetails()->key.keysym.sym;
		auto* bases = _game->getSavedGame()->getBases();
		size_t limit = std::min(bases->size(), (size_t)8);
		for (size_t i = 0; i < limit; ++i)
		{
			if (key == baseKeys[i])
			{
				Base *newBase = bases->at(i);
				if (newBase != _base)
				{
					_base = newBase;
					fillProductionList(0);
				}
				break;
			}
		}
	}
}

}
