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
#include "ManufactureStartState.h"
#include <sstream>
#include <algorithm>
#include "../Interface/Window.h"
#include "../Interface/TextButton.h"
#include "../Interface/Text.h"
#include "../Interface/TextList.h"
#include "../Engine/Action.h"
#include "../Engine/Game.h"
#include "../Engine/LocalizedText.h"
#include "../Engine/Options.h"
#include "../Menu/ErrorMessageState.h"
#include "../Engine/Unicode.h"
#include "../Mod/Mod.h"
#include "../Mod/RuleItem.h"
#include "../Mod/RuleManufacture.h"
#include "../Savegame/Base.h"
#include "../Savegame/ItemContainer.h"
#include "../Savegame/Transfer.h"
#include "ManufactureInfoState.h"
#include "ManufactureResourceState.h"
#include "../Savegame/SavedGame.h"
#include "../Mod/RuleInterface.h"
#include "../Mod/RuleCraft.h"
#include "../Mod/ArticleDefinition.h"
#include "../Ufopaedia/Ufopaedia.h"

namespace OpenXcom
{

/**
 * Initializes all the elements in the productions start screen.
 * @param game Pointer to the core game.
 * @param base Pointer to the base to get info from.
 * @param item The RuleManufacture to produce.
 */
ManufactureStartState::ManufactureStartState(Base *base, RuleManufacture *item) :  _base(base), _item(item)
{
	_screen = false;

	_window = new Window(this, 320, 160, 0, 20);
	_btnCancel = new TextButton(136, 16, 16, 155);
	_txtTitle = new Text(320, 17, 0, 30);
	_txtManHour = new Text(290, 9, 16, 50);
	_txtCost = new Text(290, 9, 16, 60);
	_txtWorkSpace = new Text(290, 9, 16, 70);

	_txtRequiredItemsTitle = new Text(290, 9, 16, 84);
	_txtItemNameColumn = new Text(60, 16, 30, 92);
	_txtUnitRequiredColumn = new Text(60, 16, 155, 92);
	_txtUnitAvailableColumn = new Text(60, 16, 230, 92);
	_lstRequiredItems = new TextList(270, 40, 30, 108);

	_btnStart = new TextButton(136, 16, 168, 155);

	// Set palette
	setInterface("allocateManufacture");

	add(_window, "window", "allocateManufacture");
	add(_txtTitle, "text", "allocateManufacture");
	add(_txtManHour, "text", "allocateManufacture");
	add(_txtCost, "text", "allocateManufacture");
	add(_txtWorkSpace, "text", "allocateManufacture");
	add(_btnCancel, "button", "allocateManufacture");

	add(_txtRequiredItemsTitle, "text", "allocateManufacture");
	add(_txtItemNameColumn, "text", "allocateManufacture");
	add(_txtUnitRequiredColumn, "text", "allocateManufacture");
	add(_txtUnitAvailableColumn, "text", "allocateManufacture");
	add(_lstRequiredItems, "list", "allocateManufacture");

	add(_btnStart, "button", "allocateManufacture");

	centerAllSurfaces();

	setWindowBackground(_window, "allocateManufacture");

	_txtTitle->setText(tr(_item->getName()));
	_txtTitle->setBig();
	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->onMouseClick((ActionHandler)&ManufactureStartState::txtTitleClick, SDL_BUTTON_MIDDLE);

	_txtManHour->setText(tr("STR_ENGINEER_HOURS_TO_PRODUCE_ONE_UNIT").arg(_item->getManufactureTime()));

	_txtCost->setText(tr("STR_COST_PER_UNIT_").arg(Unicode::formatFunding(_item->getManufactureCost())));

	_txtWorkSpace->setText(tr("STR_WORK_SPACE_REQUIRED").arg(_item->getRequiredSpace()));

	_btnCancel->setText(tr("STR_CANCEL_UC"));
	_btnCancel->onMouseClick((ActionHandler)&ManufactureStartState::btnCancelClick);
	_btnCancel->onKeyboardPress((ActionHandler)&ManufactureStartState::btnCancelClick, Options::keyCancel);
	_btnCancel->onKeyboardPress((ActionHandler)&ManufactureStartState::handleKeyPress);

	_txtRequiredItemsTitle->setText(tr("STR_SPECIAL_MATERIALS_REQUIRED"));
	_txtRequiredItemsTitle->setAlign(ALIGN_CENTER);

	_txtItemNameColumn->setText(tr("STR_ITEM_REQUIRED"));
	_txtItemNameColumn->setWordWrap(true);

	_txtUnitRequiredColumn->setText(tr("STR_UNITS_REQUIRED"));
	_txtUnitRequiredColumn->setWordWrap(true);

	_txtUnitAvailableColumn->setText(tr("STR_UNITS_AVAILABLE"));
	_txtUnitAvailableColumn->setWordWrap(true);

	_lstRequiredItems->setColumns(3, 140, 75, 55);
	_lstRequiredItems->setBackground(_window);
	_lstRequiredItems->setSelectable(true);
	_lstRequiredItems->onMouseClick((ActionHandler)&ManufactureStartState::lstRequiredItemsClick, SDL_BUTTON_LEFT);
	_lstRequiredItems->onMouseClick((ActionHandler)&ManufactureStartState::lstRequiredItemsClick, SDL_BUTTON_MIDDLE);

	_btnStart->setText(tr("STR_START_PRODUCTION"));
	_btnStart->onMouseClick((ActionHandler)&ManufactureStartState::btnStartClick);
	_btnStart->onKeyboardPress((ActionHandler)&ManufactureStartState::btnStartClick, Options::keyOk);

	updateRequiredItems();

	if (_item)
	{
		// mark new as normal
		if (_game->getSavedGame()->getManufactureRuleStatus(_item->getName()) == RuleManufacture::MANU_STATUS_NEW)
		{
			_game->getSavedGame()->setManufactureRuleStatus(_item->getName(), RuleManufacture::MANU_STATUS_NORMAL);
		}
	}
}

void ManufactureStartState::init()
{
	State::init();
	if (_autoClose)
	{
		_game->popState();
		return;
	}
	updateRequiredItems();
}

void ManufactureStartState::updateRequiredItems()
{
	if (_base && _game->getSavedGame()->getBases()->size() > 1)
	{
		_txtTitle->setText(std::string(tr(_item->getName()).c_str()) + " (" + _base->getName() + ")");
	}
	else
	{
		_txtTitle->setText(tr(_item->getName()));
	}

	_lstRequiredItems->clearList();
	_rowItems.clear();

	Uint8 enoughColor = _game->getMod()->getInterface("allocateManufacture")->getElement("list")->color;
	Uint8 missingColor = _game->getMod()->getInterface("allocateManufacture")->getElement("list")->color2;
	Uint8 inTransitColor = 213;
	if (auto* transitEl = _game->getMod()->getInterface("allocateManufacture")->getElement("inTransit"))
	{
		if (transitEl->color != 0)
		{
			inTransitColor = transitEl->color;
		}
	}

	bool productionPossible = _item->haveEnoughMoneyForOneMoreUnit(_game->getSavedGame()->getFunds());
	if ((~_base->getProvidedBaseFunc({}) & _item->getRequireBaseFunc()).any())
	{
		productionPossible = false;
	}
	bool hasRequirements = _item->getRequiredCrafts().size() > 0 || _item->getRequiredItems().size() > 0;
	int row = 0;
	for (auto& iter : _item->getRequiredCrafts())
	{
		auto count = _base->getCraftCountForProduction(iter.first);

		std::ostringstream s1, s2;
		s1 << iter.second;
		s2 << count;
		productionPossible &= (count >= iter.second);
		_lstRequiredItems->addRow(3, tr(iter.first->getType()).c_str(), s1.str().c_str(), s2.str().c_str());
		_rowItems.push_back({ nullptr, iter.first, 0, false });
		_lstRequiredItems->setCellColor(row, 1, _lstRequiredItems->getSecondaryColor());
		_lstRequiredItems->setCellColor(row, 2, _lstRequiredItems->getSecondaryColor());
		row++;
	}
	for (auto& iter : _item->getRequiredItems())
	{
		auto count = _base->getStorageItems()->getItem(iter.first);
		int inTransit = 0;
		for (const auto* transfer : *_base->getTransfers())
		{
			if (transfer->getType() == TRANSFER_ITEM && transfer->getItems() == iter.first)
			{
				inTransit += transfer->getQuantity();
			}
		}

		std::ostringstream s1, s2;
		s1 << iter.second;
		s2 << count;
		bool enough = (count >= iter.second);
		int missingQty = std::max(0, iter.second - count - inTransit);
		productionPossible &= enough;
		_lstRequiredItems->addRow(3, tr(iter.first->getType()).c_str(), s1.str().c_str(), s2.str().c_str());
		_rowItems.push_back({ iter.first, nullptr, missingQty, true });
		Uint8 rowColor = missingColor;
		if (enough)
		{
			rowColor = enoughColor;
		}
		else if (inTransit > 0)
		{
			rowColor = inTransitColor;
		}
		_lstRequiredItems->setRowColor(row, rowColor);
		row++;
	}
	if (_item->getSpawnedPersonType() != "")
	{
		if (_base->getAvailableQuarters() <= _base->getUsedQuarters())
		{
			productionPossible = false;
		}

		_lstRequiredItems->addRow(1, tr("STR_PERSON_JOINING").c_str());
		_rowItems.push_back({ nullptr, nullptr, 0, false });
		_lstRequiredItems->setCellColor(row, 0, _lstRequiredItems->getSecondaryColor());
		row++;

		std::ostringstream s1;
		s1 << Unicode::TOK_COLOR_FLIP << 1;
		_lstRequiredItems->addRow(2, tr(_item->getSpawnedPersonName() != "" ? _item->getSpawnedPersonName() : _item->getSpawnedPersonType()).c_str(), s1.str().c_str());
		_rowItems.push_back({ nullptr, 0 });
		row++;
	}
	if (!_item->getRandomProducedItems().empty())
	{
		_lstRequiredItems->addRow(1, tr("STR_RANDOM_PRODUCTION_DISCLAIMER").c_str());
		_rowItems.push_back({ nullptr, 0 });
		_lstRequiredItems->setCellColor(row, 0, _lstRequiredItems->getSecondaryColor());
		row++;
	}
	bool hasVanillaOutput = false;
	if (_item->getProducedItems().size() == 1)
	{
		const RuleItem* match = _game->getMod()->getItem(_item->getName(), false);
		if (match)
		{
			auto iter = _item->getProducedItems().find(match);
			if (iter != _item->getProducedItems().end())
			{
				hasVanillaOutput = ((*iter).second == 1);
			}
		}
	}
	if (!hasVanillaOutput && !_item->getProducedItems().empty())
	{
		_lstRequiredItems->addRow(1, tr("STR_UNITS_PRODUCED").c_str());
		_rowItems.push_back({ nullptr, 0 });
		_lstRequiredItems->setCellColor(row, 0, _lstRequiredItems->getSecondaryColor());
		row++;

		for (auto& iter : _item->getProducedItems())
		{
			std::ostringstream s1;
			s1 << Unicode::TOK_COLOR_FLIP << iter.second;
			_lstRequiredItems->addRow(2, tr(iter.first->getType()).c_str(), s1.str().c_str());
			_rowItems.push_back({ iter.first, nullptr, 0, false });
			row++;
		}
	}

	_txtRequiredItemsTitle->setVisible(hasRequirements);
	_txtItemNameColumn->setVisible(hasRequirements);
	_txtUnitRequiredColumn->setVisible(hasRequirements);
	_txtUnitAvailableColumn->setVisible(hasRequirements);
	_lstRequiredItems->setVisible(row);
	_btnStart->setVisible(productionPossible);
}

static void tryOpenUfopaedia(Game *game, const std::string &id, const std::vector<const RuleResearch*> &reqs)
{
	ArticleDefinition *art = game->getMod()->getUfopaediaArticle(id, false);
	if (!art) art = game->getMod()->getUfopaediaArticle(id + "_UC", false);
	if (art && (game->getSavedGame()->isResearched(reqs) || Ufopaedia::isArticleAvailable(game->getSavedGame(), art)))
		Ufopaedia::openArticle(game, id);
}

void ManufactureStartState::lstRequiredItemsClick(Action *action)
{
	size_t sel = _lstRequiredItems->getSelectedRow();
	if (sel >= _rowItems.size()) return;
	const auto &r = _rowItems[sel];
	if (_game->isLeftClick(action, true) && r.reqRes && r.item)
		_game->pushState(new ManufactureResourceState(_base, r.item, r.missing));
	else if (_game->isMiddleClick(action, true) && _game->isCtrlPressed(true))
	{
		if (r.item) tryOpenUfopaedia(_game, r.item->getUfopediaType(), r.item->getRequirements());
		else if (r.craft) tryOpenUfopaedia(_game, r.craft->getType(), r.craft->getRequirements());
	}
}

void ManufactureStartState::txtTitleClick(Action *action)
{
	if (_game->isMiddleClick(action, true) && _game->isCtrlPressed(true) && _item)
		tryOpenUfopaedia(_game, _item->getUfopediaType(), _item->getRequirements());
}

/**
 * Returns to previous screen.
 * @param action A pointer to an Action.
 */
void ManufactureStartState::btnCancelClick(Action *)
{
	_game->popState();
}

/**
 * Go to the Production settings screen.
 * @param action A pointer to an Action.
 */
void ManufactureStartState::handleKeyPress(Action *action)
{
	if (action->getDetails()->type == SDL_KEYDOWN)
	{
		SDLKey baseKeys[] = {
			Options::keyBaseSelect1, Options::keyBaseSelect2,
			Options::keyBaseSelect3, Options::keyBaseSelect4,
			Options::keyBaseSelect5, Options::keyBaseSelect6,
			Options::keyBaseSelect7, Options::keyBaseSelect8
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
					updateRequiredItems();
				}
				break;
			}
		}
	}
}

void ManufactureStartState::btnStartClick(Action *)
{
	if (_item->getProducedCraft() && _base->getAvailableHangars(_item->getProducedCraft()->getHangarType()) - _base->getUsedHangars(_item->getProducedCraft()->getHangarType()) <= 0)
	{
		_game->pushState(new ErrorMessageState(tr("STR_NO_FREE_HANGARS_FOR_CRAFT_PRODUCTION"), _palette, _game->getMod()->getInterface("basescape")->getElement("errorMessage")->color, "BACK17.SCR", _game->getMod()->getInterface("basescape")->getElement("errorPalette")->color));
	}
	else
	{
		_autoClose = false;
		_game->pushState(new ManufactureInfoState(_base, _item, this));
	}
}

}
