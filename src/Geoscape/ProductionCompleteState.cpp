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
#include <assert.h>
#include <algorithm>
#include "ProductionCompleteState.h"
#include "../Engine/Game.h"
#include "../Mod/Mod.h"
#include "../Mod/RuleManufacture.h"
#include "../Mod/RuleInterface.h"
#include "../Engine/Palette.h"
#include "../Engine/LocalizedText.h"
#include "../Interface/TextButton.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextList.h"
#include "GeoscapeState.h"
#include "../Engine/Options.h"
#include "../Basescape/BasescapeState.h"
#include "../Basescape/ManufactureState.h"
#include "../Basescape/ItemLocationsState.h"
#include "../Basescape/ManufactureDependenciesTreeState.h"
#include "../Basescape/TechTreeViewerState.h"
#include "../Ufopaedia/Ufopaedia.h"
#include "../Mod/RuleItem.h"
#include "../Savegame/Base.h"
#include "../Savegame/ItemContainer.h"
#include "../Savegame/SavedGame.h"
#include "../Savegame/Production.h"

namespace OpenXcom
{

/**
 * Initializes all the elements in a Production Complete window.
 * @param game Pointer to the core game.
 * @param base Pointer to base the production belongs to.
 * @param item Item that finished producing.
 * @param state Pointer to the Geoscape state.
 * @param endType What ended the production.
 * @param production Pointer to the production details.
 */
ProductionCompleteState::ProductionCompleteState(Base *base, const std::string &item, GeoscapeState *state, productionProgress_e endType, Production *production) : _base(base), _state(state), _endType(endType)
{
	_screen = false;

	// Keep Working: the finished job is still in the base's list here (removeProduction() comes after the popup is queued),
	// and its engineers are not free yet
	const int effectiveFreeEngineers = base->getAvailableEngineers() + (production ? production->getAssignedEngineers() : 0);
	const bool canKeepWorking = (_endType == PROGRESS_COMPLETE || _endType == PROGRESS_NOT_ENOUGH_MONEY || _endType == PROGRESS_NOT_ENOUGH_MATERIALS)
		&& base->getProductions().size() > 1
		&& effectiveFreeEngineers > 0;

	// Create objects
	_window = new Window(this, 256, 160, 32, 20, POPUP_BOTH);
	_btnOk = new TextButton(118, 18, 40, 154);
	_btnGotoBase = new TextButton(118, 18, 162, 154);
	_btnSummary = new TextButton(118, 18, 162, 154);
	_btnKeepWorking = new TextButton(240, 18, 40, 134);
	_txtNext = new Text(236, 9, 40, 124);
	_txtMessage = new Text(246, 110, 37, 35);
	_txtItem = new Text(160, 9, 47, 35);
	_txtQuantity = new Text(70, 9, 209, 35);
	_lstSummary = new TextList(224, 96, 39, 45);

	// Set palette
	setInterface("geoManufactureComplete");

	add(_window, "window", "geoManufactureComplete");
	add(_btnOk, "button", "geoManufactureComplete");
	add(_btnGotoBase, "button", "geoManufactureComplete");
	add(_btnSummary, "button", "geoManufactureComplete");
	add(_btnKeepWorking, "button", "geoManufactureComplete");
	add(_txtNext, "text1", "geoManufactureComplete");
	add(_txtMessage, "text1", "geoManufactureComplete");
	add(_txtItem, "text1", "geoManufactureComplete");
	add(_txtQuantity, "text1", "geoManufactureComplete");
	add(_lstSummary, "list", "geoManufactureComplete");

	centerAllSurfaces();

	// Set up objects
	setWindowBackground(_window, "geoManufactureComplete");

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&ProductionCompleteState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&ProductionCompleteState::btnOkClick, Options::keyCancel);

	if (_endType != PROGRESS_CONSTRUCTION)
	{
		_btnGotoBase->setText(tr("STR_ALLOCATE_MANUFACTURE"));
	}
	else
	{
		_btnGotoBase->setText(tr("STR_GO_TO_BASE"));
	}
	_btnGotoBase->onMouseClick((ActionHandler)&ProductionCompleteState::btnGotoBaseClick);

	_btnSummary->setText(tr("STR_RANDOM_PRODUCTION_SUMMARY"));
	_btnSummary->onMouseClick((ActionHandler)&ProductionCompleteState::btnSummaryClick);

	_btnKeepWorking->setText(tr("STR_KEEP_WORKING"));
	_btnKeepWorking->onMouseClick((ActionHandler)&ProductionCompleteState::btnKeepWorkingClick);
	_btnKeepWorking->setVisible(canKeepWorking);

	// named in init(): by the time the window shows, the finished job has left the list
	_txtNext->setAlign(ALIGN_CENTER);
	_txtNext->setVisible(false);

	_txtItem->setText(tr("STR_ITEM"));
	_txtItem->setVisible(false);

	_txtQuantity->setText(tr("STR_QUANTITY_UC"));
	_txtQuantity->setVisible(false);

	_lstSummary->setColumns(2, 162, 46);
	_lstSummary->setBackground(_window);
	_lstSummary->setSelectable(true);
	_lstSummary->setMargin(8);
	_lstSummary->setVisible(false);
	_lstSummary->onMouseClick((ActionHandler)&ProductionCompleteState::lstSummaryClick, SDL_BUTTON_RIGHT);
	_lstSummary->onMouseClick((ActionHandler)&ProductionCompleteState::lstSummaryMiddleClick, SDL_BUTTON_MIDDLE);
	_lstSummary->onKeyboardPress((ActionHandler)&ProductionCompleteState::lstSummaryHoldKey, Options::keyItemLocationsHold);

	if (production && !production->getRules()->getRandomProducedItems().empty())
	{
		_btnGotoBase->setVisible(false);
		_randomProductionInfo = production->getRandomProductionInfo(); // local copy is necessary
		_initialProductionInfo = _randomProductionInfo;
		_index.reserve(_randomProductionInfo.size());
		for (auto& each : production->getRandomProductionInfo())
		{
			std::ostringstream ss;
			ss << each.second;
			_lstSummary->addRow(2, tr(each.first).c_str(), ss.str().c_str());
			_index.push_back(each.first);
			const RuleItem *rIt = _game->getMod()->getItem(each.first, false);
			_storageSnapshot[each.first] = rIt ? _base->getStorageItems()->getItem(rIt) : 0;
		}
	}
	else
	{
		_btnSummary->setVisible(false);
	}

	_txtMessage->setAlign(ALIGN_CENTER);
	_txtMessage->setVerticalAlign(ALIGN_MIDDLE);
	_txtMessage->setBig();
	if (canKeepWorking)
	{
		_txtMessage->setHeight(85);
	}
	_txtMessage->setWordWrap(true);
	std::string s;
	switch(_endType)
	{
	case PROGRESS_CONSTRUCTION:
		s = tr("STR_CONSTRUCTION_OF_FACILITY_AT_BASE_IS_COMPLETE").arg(item).arg(base->getName());
		break;
	case PROGRESS_COMPLETE:
		s = tr("STR_PRODUCTION_OF_ITEM_AT_BASE_IS_COMPLETE").arg(item).arg(base->getName());
		break;
	case PROGRESS_NOT_ENOUGH_MONEY:
		s = tr("STR_NOT_ENOUGH_MONEY_TO_PRODUCE_ITEM_AT_BASE").arg(item).arg(base->getName());
		break;
	case PROGRESS_NOT_ENOUGH_MATERIALS:
		s = tr("STR_NOT_ENOUGH_SPECIAL_MATERIALS_TO_PRODUCE_ITEM_AT_BASE").arg(item).arg(base->getName());
		break;
	case PROGRESS_NOT_ENOUGH_LIVING_SPACE:
		s = tr("STR_NOT_ENOUGH_LIVING_SPACE_AT_BASE").arg(item).arg(base->getName());
		break;
	default:
		assert(false);
	}
	Uint8 altColor = Palette::blockOffset(8) + 10;
	RuleInterface *ruleInterface = _game->getMod()->getInterface("geoManufactureComplete");
	if (ruleInterface)
	{
		const Element *text1 = ruleInterface->getElement("text1");
		const Element *text2 = ruleInterface->getElement("text2");
		const Element *button = ruleInterface->getElement("button");
		if (text2 && (!text1 || text2->color != text1->color))
		{
			altColor = text2->color;
		}
		else if (button && (!text1 || button->color != text1->color))
		{
			altColor = button->color;
		}
	}
	_txtMessage->setSecondaryColor(altColor);
	_txtNext->setSecondaryColor(altColor);
	_txtMessage->setText(s);
}

/**
 *
 */
ProductionCompleteState::~ProductionCompleteState()
{

}

/**
 * The job Keep Working gives the free engineers to: the top of the base's list; with the option
 * "Keep working: the biggest job" - the job with the most engineers assigned now (the upper one of equals,
 * the top one when all have none). Used by both the label and the button, so they always name the same job.
 */
static Production* keepWorkingTarget(const std::vector<Production*>& productions)
{
	if (productions.empty())
	{
		return nullptr;
	}
	Production* best = productions[0];
	if (Options::oxceKeepWorkingMost)
	{
		for (Production* p : productions)
		{
			if (p->getAssignedEngineers() > best->getAssignedEngineers())
			{
				best = p;
			}
		}
	}
	return best;
}

/**
 * Names the job Keep Working gives the free engineers to: as btnKeepWorkingClick() takes it.
 */
void ProductionCompleteState::init()
{
	State::init();
	syncWithStorage();
	const auto& productions = _base->getProductions();
	const bool show = _btnKeepWorking->getVisible() && !productions.empty();
	if (show)
	{
		_txtNext->setText(tr("STR_KEEP_WORKING_NEXT").arg(tr(keepWorkingTarget(productions)->getRules()->getName())));
	}
	_txtNext->setVisible(show);
}

/**
 * Assigns all free engineers at this base to the top production item (or the one with the most
 * engineers, see keepWorkingTarget), then closes.
 * @param action Pointer to an action.
 */
void ProductionCompleteState::btnKeepWorkingClick(Action *)
{
	const auto& productions = _base->getProductions();
	if (!productions.empty())
	{
		Production* top = keepWorkingTarget(productions);
		int freeEngineers = _base->getAvailableEngineers();
		int freeWorkshop = _base->getAvailableWorkshops() - _base->getUsedWorkshops();
		// If the job is queued (0 engineers), its required space isn't counted
		// in getUsedWorkshops() yet - but assigning engineers activates it, so deduct now.
		if (top->isQueuedOnly())
		{
			freeWorkshop -= top->getRules()->getRequiredSpace();
		}
		int canAssign = std::min(freeEngineers, freeWorkshop);
		if (canAssign > 0)
		{
			top->setAssignedEngineers(top->getAssignedEngineers() + canAssign);
			_base->setEngineers(_base->getEngineers() - canAssign);
		}
	}
	_game->popState();
}

/**
 * Closes the window.
 * @param action Pointer to an action.
 */
void ProductionCompleteState::btnOkClick(Action *)
{
	_game->popState();
}

/**
 * Goes to the base for the respective production.
 * @param action Pointer to an action.
 */
void ProductionCompleteState::btnGotoBaseClick(Action *)
{
	_state->timerReset();
	_game->popState();
	if (_endType != PROGRESS_CONSTRUCTION)
	{
		_game->pushState(new ManufactureState(_base));
	}
	else
	{
		_game->pushState(new BasescapeState(_base, _state->getGlobe()));
	}
}

/**
 * Displays the random production info.
 * @param action Pointer to an action.
 */
void ProductionCompleteState::btnSummaryClick(Action *)
{
	_btnSummary->setVisible(false);
	_txtMessage->setVisible(false);

	if (_btnKeepWorking->getVisible() && !_base->getProductions().empty())
	{
		_lstSummary->setHeight(72);
	}
	else
	{
		_btnKeepWorking->setVisible(false);
		_txtNext->setVisible(false);
	}

	_btnGotoBase->setVisible(true);
	_txtItem->setVisible(true);
	_txtQuantity->setVisible(true);
	_lstSummary->setVisible(true);
}

/**
 * Sells the selected item(s)... unless they were sold, transferred or otherwise disposed of earlier already.
 * @param action Pointer to an action.
 */
void ProductionCompleteState::syncWithStorage()
{
	if (_initialProductionInfo.empty() || !_base) return;
	bool changed = false;
	for (const auto &pair : _initialProductionInfo)
	{
		const std::string &name = pair.first;
		int initQ = pair.second;
		auto *itemRule = _game->getMod()->getItem(name, false);
		if (!itemRule) continue;
		int now = _base->getStorageItems()->getItem(itemRule);
		int delta = now - _storageSnapshot[name];
		_storageSnapshot[name] = now;
		if (delta < 0)
		{
			int curQ = _randomProductionInfo[name];
			int nextQ = std::max(0, curQ + delta);
			if (nextQ != curQ)
			{
				_randomProductionInfo[name] = nextQ;
				if (nextQ <= 0) { _randomProductionInfo.erase(name); _index.erase(std::remove(_index.begin(), _index.end(), name), _index.end()); }
				changed = true;
			}
		}
		else if (delta > 0)
		{
			int curQ = _randomProductionInfo.count(name) ? _randomProductionInfo[name] : 0;
			int addBack = std::min(delta, std::max(0, initQ - curQ));
			if (addBack > 0)
			{
				_randomProductionInfo[name] = curQ + addBack;
				if (std::find(_index.begin(), _index.end(), name) == _index.end()) _index.push_back(name);
				changed = true;
			}
		}
	}
	if (!changed) return;
	auto scrollPos = _lstSummary->getScroll();
	_lstSummary->clearList();
	for (const auto& name : _index) { std::ostringstream ss; ss << _randomProductionInfo[name]; _lstSummary->addRow(2, tr(name).c_str(), ss.str().c_str()); }
	_lstSummary->scrollTo(scrollPos);
}

void ProductionCompleteState::lstSummaryClick(Action *)
{
	unsigned int sel = _lstSummary->getSelectedRow();
	if (sel >= _index.size()) return;
	std::string itemName = _index[sel];
	auto* itemRule = _game->getMod()->getItem(itemName, false);
	if (!itemRule) return;
	if (!_game->isCtrlPressed(true))
	{
		_game->pushState(new ManufactureDependenciesTreeState(itemRule->getType(), _base));
		return;
	}
	auto scrollPos = _lstSummary->getScroll();
	int itemCount = _randomProductionInfo[itemName];
	if (_base->getStorageItems()->getItem(itemRule) < itemCount) { itemCount = _base->getStorageItems()->getItem(itemRule); _randomProductionInfo[itemName] -= itemCount; _initialProductionInfo[itemName] = std::max(0, _initialProductionInfo[itemName] - itemCount); }
	else { _randomProductionInfo.erase(itemName); _initialProductionInfo.erase(itemName); _storageSnapshot.erase(itemName); _index.erase(_index.begin() + sel); }
	if (itemCount > 0)
	{
		_game->getSavedGame()->setFunds(_game->getSavedGame()->getFunds() + (int64_t)itemRule->getSellCostAdjusted(_base, _game->getSavedGame()) * itemCount);
		_base->getStorageItems()->removeItem(itemRule, itemCount);
		if (_storageSnapshot.count(itemName)) _storageSnapshot[itemName] = _base->getStorageItems()->getItem(itemRule);
	}
	_lstSummary->clearList();
	for (const auto& name : _index) { std::ostringstream ss; ss << _randomProductionInfo[name]; _lstSummary->addRow(2, tr(name).c_str(), ss.str().c_str()); }
	_lstSummary->scrollTo(scrollPos);
}

void ProductionCompleteState::lstSummaryHoldKey(Action *)
{
	if (!_lstSummary->isHovered() || !_lstSummary->getVisible()) return;
	unsigned int sel = _lstSummary->getSelectedRow();
	if (sel >= _index.size()) return;
	const RuleItem *rule = _game->getMod()->getItem(_index[sel], false);
	if (rule && _base) _game->pushState(new ItemLocationsState(rule, Options::keyItemLocationsHold, _base));
}

void ProductionCompleteState::lstSummaryMiddleClick(Action *)
{
	unsigned int sel = _lstSummary->getSelectedRow();
	if (sel >= _index.size()) return;
	const RuleItem *rule = _game->getMod()->getItem(_index[sel], false);
	if (!rule) return;
	std::string articleId = rule->getUfopediaType();
	const RuleResearch *topic = _game->getMod()->getResearch(articleId, false);
	if (_game->isCtrlPressed(true)) { if (topic) Ufopaedia::openArticle(_game, articleId); }
	else if (topic) { _game->pushState(new TechTreeViewerState(topic, 0)); }
	else { auto *ttv = new TechTreeViewerState(); ttv->setSelectedTopic(rule->getType(), TTV_ITEMS); _game->pushState(ttv); }
}

}
