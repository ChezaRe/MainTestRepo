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
#include <locale>
#include "TechTreeSelectState.h"
#include "TechTreeViewerState.h"
#include "TransformationTreeViewerState.h"
#include "../Engine/Action.h"
#include "../Engine/Exception.h"
#include "../Engine/Game.h"
#include "../Mod/Mod.h"
#include "../Mod/RuleArcScript.h"
#include "../Mod/RuleBaseFacility.h"
#include "../Mod/RuleCraft.h"
#include "../Mod/RuleInterface.h"
#include "../Mod/RuleItem.h"
#include "../Mod/RuleManufacture.h"
#include "../Mod/RuleResearch.h"
#include "../Mod/RuleSoldier.h"
#include "../Mod/RuleSoldierTransformation.h"
#include "../Mod/RuleEventScript.h"
#include "../Mod/RuleMissionScript.h"
#include "../Engine/LocalizedText.h"
#include "../Engine/Options.h"
#include "../Savegame/SavedGame.h"
#include "../Interface/TextButton.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextEdit.h"
#include "../Interface/TextList.h"

namespace OpenXcom
{

std::string TechTreeSelectState::_lastSearch;

/**
 * Initializes all the elements on the UI.
 * @param parent Pointer to parent state.
 */
TechTreeSelectState::TechTreeSelectState(TechTreeViewerState *parent) : _parent(parent), _ignoreFirstRelease(!_lastSearch.empty())
{
	_screen = false;

	_window = new Window(this, 230, 140, 45, 32);
	_btnQuickSearch = new TextEdit(this, 198, 9, 53, 52);
	_txtTitle = new Text(182, 9, 53, 42);
	_lstTopics = new TextList(198, 80, 53, 62);
	_btnOk = new TextButton(206, 16, 57, 145);

	// Set palette
	setInterface("techTreeSelect");

	add(_window, "window", "techTreeSelect");
	add(_btnQuickSearch, "button", "techTreeSelect");
	add(_txtTitle, "text", "techTreeSelect");
	add(_btnOk, "button", "techTreeSelect");
	add(_lstTopics, "list", "techTreeSelect");

	centerAllSurfaces();

	// Set up objects
	setWindowBackground(_window, "techTreeSelect");

	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(tr("STR_AVAILABLE_TOPICS"));

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&TechTreeSelectState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&TechTreeSelectState::btnOkClick, Options::keyCancel);

	_lstTopics->setColumns(1, 198);
	_lstTopics->setSelectable(true);
	_lstTopics->setBackground(_window);
	_lstTopics->setMargin(0);
	_lstTopics->setAlign(ALIGN_CENTER);
	_lstTopics->onMouseClick((ActionHandler)&TechTreeSelectState::onSelectTopic);

	_btnQuickSearch->setText(_lastSearch); // redraw
	_btnQuickSearch->setDrawBackground(false);
	_btnQuickSearch->onEnter((ActionHandler)&TechTreeSelectState::btnQuickSearchApply);
	_btnQuickSearch->setVisible(true);
	_btnQuickSearch->setFocus(_lastSearch.empty());

	_btnOk->onKeyboardRelease((ActionHandler)&TechTreeSelectState::btnQuickSearchToggle, Options::keyToggleQuickSearch);
}

TechTreeSelectState::~TechTreeSelectState()
{
}

/**
* Initializes the screen (fills the lists).
*/
void TechTreeSelectState::init()
{
	State::init();
	initLists();
}

/**
 * Returns to the previous screen.
 * @param action Pointer to an action.
 */
void TechTreeSelectState::btnOkClick(Action *)
{
	_game->popState();
}

/**
* Quick search toggle.
* @param action Pointer to an action.
*/
void TechTreeSelectState::btnQuickSearchToggle(Action *action)
{
	if (_ignoreFirstRelease)
	{
		_ignoreFirstRelease = false;
		return;
	}
	if (_btnQuickSearch->getVisible())
	{
		_btnQuickSearch->setText("");
		_lastSearch = "";
		_btnQuickSearch->setFocus(true);
		btnQuickSearchApply(action);
	}
	else
	{
		_btnQuickSearch->setVisible(true);
		_btnQuickSearch->setFocus(true);
	}
}

/**
* Quick search.
* @param action Pointer to an action.
*/
void TechTreeSelectState::btnQuickSearchApply(Action *)
{
	initLists();
}

/**
* Shows the filtered topics.
*/
void TechTreeSelectState::initLists()
{
	std::string searchString = _btnQuickSearch->getText();
	_lastSearch = searchString;
	Unicode::upperCase(searchString);

	_firstManufacturingTopicIndex = 0;
	_firstFacilitiesTopicIndex = 0;
	_firstItemTopicIndex = 0;
	_firstCraftTopicIndex = 0;
	_firstTransformationTopicIndex = 0;
	_firstBaseFuncTopicIndex = 0;
	_firstSoldierTypeTopicIndex = 0;

	_availableTopics.clear();
	_lstTopics->clearList();

	if (searchString.length() < 3)
	{
		_lstTopics->addRow(1, tr("STR_QS_THREE_LETTERS_A").c_str());
		_lstTopics->addRow(1, tr("STR_QS_THREE_LETTERS_B").c_str());
		return;
	}

	int row = 0;
	std::unordered_set<std::string> tmpList;
	if (searchString == "ASCRIPT")
	{
		for (auto& arcScriptId : *_game->getMod()->getArcScriptList())
		{
			auto arcScript = _game->getMod()->getArcScript(arcScriptId, false);
			if (arcScript)
			{
				for (auto& trigger : arcScript->getResearchTriggers())
				{
					tmpList.insert(trigger.first->getName());
				}
			}
		}
	}
	else if (searchString == "ESCRIPT")
	{
		for (auto& eventScriptId : *_game->getMod()->getEventScriptList())
		{
			auto eventScript = _game->getMod()->getEventScript(eventScriptId, false);
			if (eventScript)
			{
				for (auto& trigger : eventScript->getResearchTriggers())
				{
					tmpList.insert(trigger.first->getName());
				}
			}
		}
	}
	else if (searchString == "MSCRIPT")
	{
		for (auto& missionScriptId : *_game->getMod()->getMissionScriptList())
		{
			auto missionScript = _game->getMod()->getMissionScript(missionScriptId, false);
			if (missionScript)
			{
				for (auto& trigger : missionScript->getResearchTriggers())
				{
					tmpList.insert(trigger.first->getName());
				}
			}
		}
	}
	if (!tmpList.empty())
	{
		for (auto& tmp : tmpList)
		{
			_availableTopics.push_back(tmp);
			_lstTopics->addRow(1, tr(tmp).c_str());
			_lstTopics->setRowColor(row, _parent->getResearchColor(tmp));
			++row;
		}
		_firstManufacturingTopicIndex = row;
		_firstFacilitiesTopicIndex = row;
		_firstItemTopicIndex = row;
		_firstCraftTopicIndex = row;
		_firstTransformationTopicIndex = row;
		_firstBaseFuncTopicIndex = row;
		_firstSoldierTypeTopicIndex = row;
		return;
	}

	for (auto& res : _game->getMod()->getResearchList())
	{
		std::string projectName = tr(res);
		Unicode::upperCase(projectName);
		if (searchString == "SHAZAM")
		{
			if (_parent->isDiscoveredResearch(res))
			{
				continue;
			}
		}
		else if (projectName.find(searchString) == std::string::npos)
		{
			continue;
		}

		_availableTopics.push_back(res);
		_lstTopics->addRow(1, tr(res).c_str());
		_lstTopics->setRowColor(row, _parent->getResearchColor(res));
		++row;
	}

	_firstManufacturingTopicIndex = row;

	for (auto& manuf : _game->getMod()->getManufactureList())
	{
		std::string projectName = tr(manuf);
		Unicode::upperCase(projectName);
		if (searchString == "SHAZAM")
		{
			if (_parent->isDiscoveredManufacture(manuf))
			{
				continue;
			}
		}
		else if (projectName.find(searchString) == std::string::npos)
		{
			continue;
		}

		_availableTopics.push_back(manuf);
		std::ostringstream ss;
		ss << tr(manuf);
		ss << tr("STR_M_FLAG");
		_lstTopics->addRow(1, ss.str().c_str());
		if (!_parent->isDiscoveredManufacture(manuf))
		{
			_lstTopics->setRowColor(row, _lstTopics->getSecondaryColor());
		}
		++row;
	}

	_firstFacilitiesTopicIndex = row;

	for (auto& facType : _game->getMod()->getBaseFacilitiesList())
	{
		std::string facilityName = tr(facType);
		Unicode::upperCase(facilityName);
		if (searchString == "SHAZAM")
		{
			if (_parent->isDiscoveredFacility(facType))
			{
				continue;
			}
		}
		else if (facilityName.find(searchString) == std::string::npos)
		{
			continue;
		}

		_availableTopics.push_back(facType);
		std::ostringstream ss;
		ss << tr(facType);
		ss << tr("STR_F_FLAG");
		_lstTopics->addRow(1, ss.str().c_str());
		if (!_parent->isDiscoveredFacility(facType))
		{
			_lstTopics->setRowColor(row, _lstTopics->getSecondaryColor());
		}
		++row;
	}

	_firstItemTopicIndex = row;

	for (auto& itemType : _game->getMod()->getItemsList())
	{
		if (!_parent->isProtectedItem(itemType))
		{
			// items that are not protected at all are irrelevant for the Tech Tree Viewer!
			continue;
		}
		std::string itemName = tr(itemType);
		Unicode::upperCase(itemName);
		if (searchString == "SHAZAM")
		{
			if (_parent->isProtectedAndDiscoveredItem(itemType))
			{
				continue;
			}
		}
		else if (itemName.find(searchString) == std::string::npos)
		{
			continue;
		}

		_availableTopics.push_back(itemType);
		std::ostringstream ss;
		ss << tr(itemType);
		ss << tr("STR_I_FLAG");
		_lstTopics->addRow(1, ss.str().c_str());
		if (!_parent->isProtectedAndDiscoveredItem(itemType))
		{
			_lstTopics->setRowColor(row, _lstTopics->getSecondaryColor());
		}
		++row;
	}

	_firstCraftTopicIndex = row;

	for (auto& craftType : _game->getMod()->getCraftsList())
	{
		std::string craftName = tr(craftType);
		Unicode::upperCase(craftName);
		if (searchString == "SHAZAM")
		{
			if (_parent->isDiscoveredCraft(craftType))
			{
				continue;
			}
		}
		else if (craftName.find(searchString) == std::string::npos)
		{
			continue;
		}

		_availableTopics.push_back(craftType);
		std::ostringstream ss;
		ss << tr(craftType);
		ss << tr("STR_C_FLAG");
		_lstTopics->addRow(1, ss.str().c_str());
		if (!_parent->isDiscoveredCraft(craftType))
		{
			_lstTopics->setRowColor(row, _lstTopics->getSecondaryColor());
		}
		++row;
	}
	_firstTransformationTopicIndex = row;

	for (auto& transfType : _game->getMod()->getSoldierTransformationList())
	{
		std::string transfName = tr(transfType);
		Unicode::upperCase(transfName);
		if (searchString == "SHAZAM")
		{
			if (_parent->isDiscoveredTransformation(transfType))
				continue;
		}
		else if (transfName.find(searchString) == std::string::npos)
		{
			continue;
		}

		_availableTopics.push_back(transfType);
		Uint8 pO = 0, pC = _lstTopics->getSecondaryColor(); try { if (auto* el = _game->getMod()->getInterface("techTreeSelect")->getElement("prefixTopics")) { if (el->color) pO = el->color; if (el->color2) pC = el->color2; } } catch (Exception&) {}
		std::ostringstream ss;
		ss << "[Т] " << tr(transfType);
		_lstTopics->addRow(1, ss.str().c_str());
		if (!_parent->isDiscoveredTransformation(transfType)) _lstTopics->setRowColor(row, pC); else if (pO) _lstTopics->setRowColor(row, pO);
		++row;
	}

	_firstBaseFuncTopicIndex = row;
	std::vector<std::string> allBaseFuncs;
	std::unordered_set<std::string> seenBF, availBF;
	auto addBF = [&](RuleBaseFacilityFunctions funcs, bool ok)
	{
		if (!funcs.any()) return;
		for (const auto& fn : _game->getMod()->getBaseFunctionNames(funcs))
		{
			if (seenBF.insert(fn).second) allBaseFuncs.push_back(fn);
			if (ok) availBF.insert(fn);
		}
	};
	for (const auto& f : _game->getMod()->getBaseFacilitiesList())
		if (auto* r = _game->getMod()->getBaseFacility(f))
		{
			addBF(r->getProvidedBaseFunc(), _parent->isDiscoveredFacility(f));
			addBF(r->getRequireBaseFunc(), false);
			addBF(r->getForbiddenBaseFunc(), false);
		}
	for (const auto& x : _game->getMod()->getResearchList())
		if (auto* r = _game->getMod()->getResearch(x)) addBF(r->getRequireBaseFunc(), false);
	for (const auto& x : _game->getMod()->getManufactureList())
		if (auto* r = _game->getMod()->getManufacture(x)) addBF(r->getRequireBaseFunc(), false);
	for (const auto& x : _game->getMod()->getItemsList())
		if (auto* r = _game->getMod()->getItem(x)) addBF(r->getRequiresBuyBaseFunc(), false);
	for (const auto& x : _game->getMod()->getCraftsList())
		if (auto* r = _game->getMod()->getCraft(x)) addBF(r->getRequiresBuyBaseFunc(), false);
	for (const auto& x : _game->getMod()->getSoldierTransformationList())
		if (auto* r = _game->getMod()->getSoldierTransformation(x)) addBF(r->getRequiredBaseFuncs(), false);

	for (const auto& fn : allBaseFuncs)
	{
		std::string dn = tr(fn);
		Unicode::upperCase(dn);
		if (searchString == "SHAZAM") { if (availBF.count(fn)) continue; }
		else if (dn.find(searchString) == std::string::npos) continue;
		_availableTopics.push_back(fn);
		Uint8 fB = _lstTopics->getSecondaryColor(); try { if (auto* el = _game->getMod()->getInterface("techTreeSelect")->getElement("prefixTopics")) { if (el->border) fB = el->border; else if (el->color2) fB = el->color2; } } catch (Exception&) {}
		std::ostringstream ss;
		ss << "[Ф] " << tr(fn);
		_lstTopics->addRow(1, ss.str().c_str());
		if (!availBF.count(fn)) _lstTopics->setRowColor(row, fB);
		++row;
	}
	_firstSoldierTypeTopicIndex = row;
	for (const auto& sType : _game->getMod()->getSoldiersList())
	{
		RuleSoldier* sRule = _game->getMod()->getSoldier(sType, false);
		if (!sRule) continue;
		std::string dn = tr(sType); Unicode::upperCase(dn);
		bool ok = _game->getSavedGame()->isResearched(sRule->getRequirements());
		if (searchString == "SHAZAM") { if (ok) continue; }
		else if (dn.find(searchString) == std::string::npos) continue;
		_availableTopics.push_back(sType);
		Uint8 sO = 0, sC = _lstTopics->getSecondaryColor(); try { if (auto* el = _game->getMod()->getInterface("techTreeSelect")->getElement("prefixTopics")) { if (el->color) sO = el->color; if (el->color2) sC = el->color2; } } catch (Exception&) {}
		std::ostringstream ss; ss << "[С] " << tr(sType);
		_lstTopics->addRow(1, ss.str().c_str());
		if (!ok) _lstTopics->setRowColor(row, sC); else if (sO) _lstTopics->setRowColor(row, sO);
		++row;
	}
}

/**
* Selects the topic.
* @param action Pointer to an action.
*/
void TechTreeSelectState::onSelectTopic(Action *)
{
	size_t index = _lstTopics->getSelectedRow();
	if (index >= _availableTopics.size())
		return;

	const std::string selectedTopic = _availableTopics[index];

	TTVMode topicType = TTV_RESEARCH;
	if (index >= _firstSoldierTypeTopicIndex) topicType = TTV_SOLDIER_TYPES;
	else if (index >= _firstBaseFuncTopicIndex) topicType = TTV_BASE_FUNC;
	else if (index >= _firstTransformationTopicIndex) topicType = TTV_TRANSFORMATIONS;
	else if (index >= _firstCraftTopicIndex)
	{
		topicType = TTV_CRAFTS;
	}
	else if (index >= _firstItemTopicIndex)
	{
		topicType = TTV_ITEMS;
	}
	else if (index >= _firstFacilitiesTopicIndex)
	{
		topicType = TTV_FACILITIES;
	}
	else if (index >= _firstManufacturingTopicIndex)
	{
		topicType = TTV_MANUFACTURING;
	}

	if (topicType == TTV_TRANSFORMATIONS || topicType == TTV_SOLDIER_TYPES)
	{
		TrTVMode m = (topicType == TTV_TRANSFORMATIONS) ? TRTV_TRANSFORMATION : TRTV_SOLDIER_TYPE;
		_game->popState();
		_game->pushState(new TransformationTreeViewerState(selectedTopic, m, _parent));
		return;
	}
	_parent->setSelectedTopic(selectedTopic, topicType);

	_game->popState();
}

}
