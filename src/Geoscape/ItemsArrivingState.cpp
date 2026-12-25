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
#include "ItemsArrivingState.h"
#include "../Basescape/BasescapeState.h"
#include "../Basescape/ItemLocationsState.h"
#include "../Basescape/ManufactureDependenciesTreeState.h"
#include "../Basescape/TechTreeViewerState.h"
#include "../Ufopaedia/Ufopaedia.h"
#include "../Engine/Game.h"
#include "../Engine/Options.h"
#include "../Interface/Text.h"
#include "../Interface/TextButton.h"
#include "../Interface/TextList.h"
#include "../Interface/Window.h"
#include "../Mod/Mod.h"
#include "../Mod/RuleItem.h"
#include "../Savegame/Base.h"
#include "../Savegame/ItemContainer.h"
#include "../Savegame/Craft.h"
#include "../Savegame/SavedGame.h"
#include "../Savegame/Transfer.h"
#include "GeoscapeState.h"
#include <algorithm>
#include <sstream>

namespace OpenXcom
{

/**
 * Initializes all the elements in the Items Arriving window.
 * @param game Pointer to the core game.
 * @param state Pointer to the Geoscape state.
 */
ItemsArrivingState::ItemsArrivingState(GeoscapeState *state) : _state(state), _base(0)
{
	_screen = false;

	// Create objects
	_window = new Window(this, 320, 184, 0, 8, POPUP_BOTH);
	_btnOk = new TextButton(142, 16, 16, 166);
	_btnGotoBase = new TextButton(142, 16, 162, 166);
	_txtTitle = new Text(310, 17, 5, 18);
	_txtItem = new Text(114, 9, 16, 34);
	_txtQuantity = new Text(54, 9, 152, 34);
	_txtDestination = new Text(112, 9, 212, 34);
	_lstTransfers = new TextList(271, 112, 14, 50);

	// Set palette
	setInterface("itemsArriving");

	add(_window, "window", "itemsArriving");
	add(_btnOk, "button", "itemsArriving");
	add(_btnGotoBase, "button", "itemsArriving");
	add(_txtTitle, "text1", "itemsArriving");
	add(_txtItem, "text1", "itemsArriving");
	add(_txtQuantity, "text1", "itemsArriving");
	add(_txtDestination, "text1", "itemsArriving");
	add(_lstTransfers, "text2", "itemsArriving");

	centerAllSurfaces();

	// Set up objects
	setWindowBackground(_window, "itemsArriving");

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&ItemsArrivingState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&ItemsArrivingState::btnOkClick, Options::keyCancel);

	_btnGotoBase->setText(tr("STR_GO_TO_BASE"));
	_btnGotoBase->onMouseClick((ActionHandler)&ItemsArrivingState::btnGotoBaseClick);
	_btnGotoBase->onKeyboardPress((ActionHandler)&ItemsArrivingState::btnGotoBaseClick, Options::keyOk);

	_txtTitle->setBig();
	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(tr("STR_ITEMS_ARRIVING"));

	_txtItem->setText(tr("STR_ITEM"));

	_txtQuantity->setText(tr("STR_QUANTITY_UC"));

	_txtDestination->setText(tr("STR_DESTINATION_UC"));

	_lstTransfers->setColumns(3, 155, 41, 98);
	_lstTransfers->setSelectable(true);
	_lstTransfers->setBackground(_window);
	_lstTransfers->setMargin(2);
	_lstTransfers->onMouseClick((ActionHandler)&ItemsArrivingState::lstTransfersClick, SDL_BUTTON_RIGHT);
	_lstTransfers->onMouseClick((ActionHandler)&ItemsArrivingState::lstTransfersMiddleClick, SDL_BUTTON_MIDDLE);
	_lstTransfers->onKeyboardPress((ActionHandler)&ItemsArrivingState::lstTransfersHoldKey, Options::keyItemLocationsHold);

	for (auto *xbase : *_game->getSavedGame()->getBases())
	{
		for (auto transferIt = xbase->getTransfers()->begin(); transferIt != xbase->getTransfers()->end();)
		{
			Transfer *transfer = (*transferIt);
			if (transfer->getHours() == 0)
			{
				_base = xbase;

				const RuleItem* rowItem = nullptr;
				// Check if we have an automated use for an item
				if (transfer->getType() == TRANSFER_ITEM)
				{
					const auto* item = transfer->getItems();
					rowItem = item;
					if (item->getBattleType() == BT_NONE)
					{
						for (auto *xcraft : *xbase->getCrafts())
						{
							xcraft->reuseItem(item);
						}
					}
				}

				// Remove transfer
				std::string rowName = transfer->getName(_game->getLanguage());
				int qty = transfer->getQuantity();
				int snap = rowItem ? xbase->getStorageItems()->getItem(rowItem) : 0;
				std::ostringstream ss;
				ss << qty;
				_lstTransfers->addRow(3, rowName.c_str(), ss.str().c_str(), xbase->getName().c_str());
				_rows.push_back({ rowItem, xbase, rowName, qty, qty, snap });
				delete transfer;
				transferIt = xbase->getTransfers()->erase(transferIt);
			}
			else
			{
				++transferIt;
			}
		}
	}
}

/**
 *
 */
ItemsArrivingState::~ItemsArrivingState()
{
}

/**
 * Returns to the previous screen.
 * @param action Pointer to an action.
 */
void ItemsArrivingState::btnOkClick(Action *)
{
	_game->popState();
}

/**
 * Goes to the base for the respective transfer.
 * @param action Pointer to an action.
 */
void ItemsArrivingState::btnGotoBaseClick(Action *)
{
	_state->timerReset();
	_game->popState();
	_game->pushState(new BasescapeState(_base, _state->getGlobe()));
}

void ItemsArrivingState::init()
{
	State::init();
	syncWithStorage();
}

void ItemsArrivingState::syncWithStorage()
{
	bool changed = false;
	for (auto &r : _rows)
	{
		if (r.item != nullptr && r.base != nullptr)
		{
			int now = r.base->getStorageItems()->getItem(r.item);
			int delta = now - r.storageSnapshot;
			r.storageSnapshot = now;
			if (delta < 0)
			{
				int nextQ = std::max(0, r.qty + delta);
				if (nextQ != r.qty) { r.qty = nextQ; changed = true; }
			}
			else if (delta > 0 && r.qty < r.initialQty)
			{
				int addBack = std::min(delta, r.initialQty - r.qty);
				if (addBack > 0) { r.qty += addBack; changed = true; }
			}
		}
	}
	if (!changed) return;
	size_t scrollPos = _lstTransfers->getScroll();
	_lstTransfers->clearList();
	for (const auto& r : _rows)
	{
		if (r.qty <= 0) continue;
		std::ostringstream ss;
		ss << r.qty;
		_lstTransfers->addRow(3, r.name.c_str(), ss.str().c_str(), r.base->getName().c_str());
	}
	_lstTransfers->scrollTo(scrollPos);
}

void ItemsArrivingState::lstTransfersClick(Action *)
{
	size_t visSel = _lstTransfers->getSelectedRow();
	size_t sel = _rows.size(), visIdx = 0;
	for (size_t i = 0; i < _rows.size(); ++i)
	{
		if (_rows[i].qty <= 0) continue;
		if (visIdx == visSel) { sel = i; break; }
		++visIdx;
	}
	if (sel >= _rows.size() || _rows[sel].item == nullptr || _rows[sel].base == nullptr) return;
	if (!_game->isCtrlPressed(true))
	{
		_game->pushState(new ManufactureDependenciesTreeState(_rows[sel].item->getType(), _rows[sel].base));
		return;
	}
	auto scrollPos = _lstTransfers->getScroll();
	const RuleItem *itemRule = _rows[sel].item;
	Base *destBase = _rows[sel].base;
	int itemCount = _rows[sel].qty;
	int stored = destBase->getStorageItems()->getItem(itemRule);
	if (stored < itemCount)
	{
		itemCount = stored;
		_rows[sel].qty -= itemCount;
		_rows[sel].initialQty = std::max(0, _rows[sel].initialQty - itemCount);
	}
	else
	{
		_rows.erase(_rows.begin() + sel);
	}
	if (itemCount > 0)
	{
		int64_t sellValue = itemRule->getSellCostAdjusted(destBase, _game->getSavedGame()) * itemCount;
		_game->getSavedGame()->setFunds(_game->getSavedGame()->getFunds() + sellValue);
		destBase->getStorageItems()->removeItem(itemRule, itemCount);
		if (sel < _rows.size() && _rows[sel].item == itemRule && _rows[sel].base == destBase)
			_rows[sel].storageSnapshot = destBase->getStorageItems()->getItem(itemRule);
	}
	_lstTransfers->clearList();
	for (const auto& r : _rows)
	{
		if (r.qty <= 0) continue;
		std::ostringstream ss;
		ss << r.qty;
		_lstTransfers->addRow(3, r.name.c_str(), ss.str().c_str(), r.base->getName().c_str());
	}
	_lstTransfers->scrollTo(scrollPos);
}

void ItemsArrivingState::lstTransfersHoldKey(Action *)
{
	if (!_lstTransfers->isHovered()) return;
	size_t visSel = _lstTransfers->getSelectedRow();
	size_t sel = _rows.size(), visIdx = 0;
	for (size_t i = 0; i < _rows.size(); ++i)
	{
		if (_rows[i].qty <= 0) continue;
		if (visIdx == visSel) { sel = i; break; }
		++visIdx;
	}
	if (sel < _rows.size() && _rows[sel].item != nullptr)
		_game->pushState(new ItemLocationsState(_rows[sel].item, Options::keyItemLocationsHold, _rows[sel].base));
}

void ItemsArrivingState::lstTransfersMiddleClick(Action *)
{
	size_t visSel = _lstTransfers->getSelectedRow();
	size_t sel = _rows.size(), visIdx = 0;
	for (size_t i = 0; i < _rows.size(); ++i)
	{
		if (_rows[i].qty <= 0) continue;
		if (visIdx == visSel) { sel = i; break; }
		++visIdx;
	}
	if (sel < _rows.size() && _rows[sel].item != nullptr)
	{
		const RuleItem *rule = _rows[sel].item;
		std::string articleId = rule->getUfopediaType();
		const RuleResearch *selectedTopic = _game->getMod()->getResearch(articleId, false);
		if (_game->isCtrlPressed(true))
		{
			if (selectedTopic)
			{
				Ufopaedia::openArticle(_game, articleId);
			}
		}
		else if (selectedTopic)
		{
			_game->pushState(new TechTreeViewerState(selectedTopic, 0));
		}
		else
		{
			TechTreeViewerState *ttv = new TechTreeViewerState();
			ttv->setSelectedTopic(rule->getType(), TTV_ITEMS);
			_game->pushState(ttv);
		}
	}
}

}
