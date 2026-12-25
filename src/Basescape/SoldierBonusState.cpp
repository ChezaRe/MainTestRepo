/*
 * Copyright 2010-2019 OpenXcom Developers.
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
#include "SoldierBonusState.h"
#include "../Engine/Action.h"
#include "../Engine/Game.h"
#include "../Engine/LocalizedText.h"
#include "../Engine/Options.h"
#include "../Engine/HelperMeta.h"
#include <sstream>
#include <unordered_set>
#include "../Engine/Unicode.h"
#include "../Interface/Text.h"
#include "../Interface/TextButton.h"
#include "../Interface/TextEdit.h"
#include "../Interface/TextList.h"
#include "../Interface/ToggleTextButton.h"
#include "../Interface/Window.h"
#include "../Mod/ArticleDefinition.h"
#include "../Mod/Mod.h"
#include "../Mod/RuleInterface.h"
#include "../Mod/RuleSoldierBonus.h"
#include "../Mod/RuleSoldierTransformation.h"
#include "../Savegame/Base.h"
#include "../Savegame/SavedGame.h"
#include "../Savegame/Soldier.h"
#include "../Ufopaedia/StatsForNerdsState.h"
#include "TechTreeViewerState.h"
#include "TransformationTreeViewerState.h"

namespace OpenXcom
{

/**
 * Initializes all the elements in the SoldierBonus window.
 * @param base Pointer to the base to get info from.
 * @param soldier ID of the selected soldier.
 */
SoldierBonusState::SoldierBonusState(Base *base, size_t soldier) : _base(base), _soldier(soldier)
{
	_screen = false;

	// Create objects
	_window = new Window(this, 192, 160, 64, 20, POPUP_BOTH);
	_btnSummary = new ToggleTextButton(84, 16, 73, 156);
	_btnCancel = new TextButton(84, 16, 164, 156);
	_txtTitle = new Text(182, 16, 69, 28);
	_txtType = new Text(90, 9, 80, 52);
	_btnQuickSearch = new TextEdit(this, 64, 9, 175, 52);
	_lstBonuses = new TextList(158, 80, 73, 68);
	_lstSummary = new TextList(158, 80, 73, 68);

	// Set palette
	setInterface("soldierBonus");

	add(_window, "window", "soldierBonus");
	add(_btnSummary, "button", "soldierBonus");
	add(_btnCancel, "button", "soldierBonus");
	add(_txtTitle, "text", "soldierBonus");
	add(_txtType, "text", "soldierBonus");
	add(_btnQuickSearch, "button", "soldierBonus");
	add(_lstBonuses, "list", "soldierBonus");
	add(_lstSummary, "list", "soldierBonus");

	centerAllSurfaces();

	// Set up objects
	setWindowBackground(_window, "soldierBonus");

	_btnSummary->setText(tr("STR_SUMMARY"));
	_btnSummary->onMouseClick((ActionHandler)&SoldierBonusState::btnSummaryClick);

	_btnCancel->setText(tr("STR_CANCEL_UC"));
	_btnCancel->onMouseClick((ActionHandler)&SoldierBonusState::btnCancelClick);
	_btnCancel->onKeyboardPress((ActionHandler)&SoldierBonusState::btnCancelClick, Options::keyCancel);
	_btnCancel->onKeyboardRelease((ActionHandler)&SoldierBonusState::btnQuickSearchToggle, Options::keyToggleQuickSearch);

	_btnQuickSearch->setText("");
	_btnQuickSearch->onEnter((ActionHandler)&SoldierBonusState::btnQuickSearchApply);
	_btnQuickSearch->setVisible(Options::oxceQuickSearchButton);

	Soldier *s = _base ? _base->getSoldiers()->at(_soldier) : _game->getSavedGame()->getDeadSoldiers()->at(_soldier);
	_txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(tr("STR_SOLDIER_BONUSES_FOR").arg(s->getName()));

	_txtType->setText(tr("STR_TYPE"));

	_lstBonuses->setColumns(1, 150);
	_lstBonuses->setSelectable(true);
	_lstBonuses->setBackground(_window);
	_lstBonuses->setMargin(8);

	fillBonusesList();

	_lstBonuses->onMouseClick((ActionHandler)&SoldierBonusState::lstBonusesClick, SDL_BUTTON_LEFT);
	_lstBonuses->onMouseClick((ActionHandler)&SoldierBonusState::lstBonusesClick, SDL_BUTTON_RIGHT);

	_lstSummary->setColumns(2, 122, 20);
	_lstSummary->setAlign(ALIGN_RIGHT, 1);
	_lstSummary->setSelectable(true);
	_lstSummary->setBackground(_window);
	_lstSummary->setMargin(8);
	_lstSummary->setVisible(false);

	int visibilityAtDark = 0;
	int visibilityAtDay = 0;
	int psiVision = 0;
	int bonusVisibilityThroughSmoke = 0;
	int bonusVisibilityThroughFire = 0;

	int frontArmor = 0, leftArmor = 0, rightArmor = 0, rearArmor = 0, underArmor = 0;
	UnitStats stats;
	bool timeRecovery = false, energyRecovery = false, moraleRecovery = false, healthRecovery = false, stunRecovery = false, manaRecovery = false;
	for (auto bonusRule : *s->getBonuses(nullptr))
	{
		frontArmor += bonusRule->getFrontArmor();
		leftArmor  += bonusRule->getLeftSideArmor();
		rightArmor += bonusRule->getRightSideArmor();
		rearArmor  += bonusRule->getRearArmor();
		underArmor += bonusRule->getUnderArmor();

		visibilityAtDark += bonusRule->getVisibilityAtDark();
		visibilityAtDay += bonusRule->getVisibilityAtDay();
		psiVision += bonusRule->getPsiVision();
		bonusVisibilityThroughSmoke += bonusRule->getVisibilityThroughSmoke();
		bonusVisibilityThroughFire += bonusRule->getVisibilityThroughFire();

		stats += *bonusRule->getStats();
		timeRecovery = timeRecovery || bonusRule->getTimeRecoveryRaw()->isModded();
		energyRecovery = energyRecovery || bonusRule->getEnergyRecoveryRaw()->isModded();
		moraleRecovery = moraleRecovery || bonusRule->getMoraleRecoveryRaw()->isModded();
		healthRecovery = healthRecovery || bonusRule->getHealthRecoveryRaw()->isModded();
		stunRecovery = stunRecovery || bonusRule->getStunRegenerationRaw()->isModded();
		manaRecovery = manaRecovery || bonusRule->getManaRecoveryRaw()->isModded();
	}
	if (stats.tu != 0)
		_lstSummary->addRow(2, tr("STR_TIME_UNITS").c_str(), std::to_string(stats.tu).c_str());
	if (stats.stamina != 0)
		_lstSummary->addRow(2, tr("STR_STAMINA").c_str(), std::to_string(stats.stamina).c_str());
	if (stats.health != 0)
		_lstSummary->addRow(2, tr("STR_HEALTH").c_str(), std::to_string(stats.health).c_str());
	if (stats.bravery != 0)
		_lstSummary->addRow(2, tr("STR_BRAVERY").c_str(), std::to_string(stats.bravery).c_str());
	if (stats.reactions != 0)
		_lstSummary->addRow(2, tr("STR_REACTIONS").c_str(), std::to_string(stats.reactions).c_str());
	if (stats.firing != 0)
		_lstSummary->addRow(2, tr("STR_FIRING_ACCURACY").c_str(), std::to_string(stats.firing).c_str());
	if (stats.throwing != 0)
		_lstSummary->addRow(2, tr("STR_THROWING_ACCURACY").c_str(), std::to_string(stats.throwing).c_str());
	if (stats.melee != 0)
		_lstSummary->addRow(2, tr("STR_MELEE_ACCURACY").c_str(), std::to_string(stats.melee).c_str());
	if (stats.strength != 0)
		_lstSummary->addRow(2, tr("STR_STRENGTH").c_str(), std::to_string(stats.strength).c_str());
	if (stats.mana != 0)
		_lstSummary->addRow(2, tr("STR_MANA_POOL").c_str(), std::to_string(stats.mana).c_str());
	if (stats.psiStrength != 0)
		_lstSummary->addRow(2, tr("STR_PSIONIC_STRENGTH").c_str(), std::to_string(stats.psiStrength).c_str());
	if (stats.psiSkill != 0)
		_lstSummary->addRow(2, tr("STR_PSIONIC_SKILL").c_str(), std::to_string(stats.psiSkill).c_str());


	helper::SingleRun gap;


	gap.reset();
	if (frontArmor != 0)
	{
		if (gap.tryRun()) _lstSummary->addRow(1, "");
		_lstSummary->addRow(2, tr("STR_FRONT_ARMOR_UC").c_str(), std::to_string(frontArmor).c_str());
	}
	if (leftArmor != 0)
	{
		if (gap.tryRun()) _lstSummary->addRow(1, "");
		_lstSummary->addRow(2, tr("STR_LEFT_ARMOR_UC").c_str(), std::to_string(leftArmor).c_str());
	}
	if (rightArmor != 0)
	{
		if (gap.tryRun()) _lstSummary->addRow(1, "");
		_lstSummary->addRow(2, tr("STR_RIGHT_ARMOR_UC").c_str(), std::to_string(rightArmor).c_str());
	}
	if (rearArmor != 0)
	{
		if (gap.tryRun()) _lstSummary->addRow(1, "");
		_lstSummary->addRow(2, tr("STR_REAR_ARMOR_UC").c_str(), std::to_string(rearArmor).c_str());
	}
	if (underArmor != 0)
	{
		if (gap.tryRun()) _lstSummary->addRow(1, "");
		_lstSummary->addRow(2, tr("STR_UNDER_ARMOR_UC").c_str(), std::to_string(underArmor).c_str());
	}


	gap.reset();
	if (visibilityAtDark != 0)
	{
		if (gap.tryRun()) _lstSummary->addRow(1, "");
		_lstSummary->addRow(2, tr("visibilityAtDark").c_str(), std::to_string(visibilityAtDark).c_str());
	}
	if (visibilityAtDay != 0)
	{
		if (gap.tryRun()) _lstSummary->addRow(1, "");
		_lstSummary->addRow(2, tr("visibilityAtDay").c_str(), std::to_string(visibilityAtDay).c_str());
	}
	if (psiVision != 0)
	{
		if (gap.tryRun()) _lstSummary->addRow(1, "");
		_lstSummary->addRow(2, tr("psiVision").c_str(), std::to_string(psiVision).c_str());
	}
	if (bonusVisibilityThroughSmoke != 0)
	{
		if (gap.tryRun()) _lstSummary->addRow(1, "");
		_lstSummary->addRow(2, tr("heatVision").c_str(), std::to_string(bonusVisibilityThroughSmoke).c_str());
	}
	if (bonusVisibilityThroughFire != 0)
	{
		if (gap.tryRun()) _lstSummary->addRow(1, "");
		_lstSummary->addRow(2, tr("visibilityThroughFire").c_str(), std::to_string(bonusVisibilityThroughFire).c_str());
	}


	if (timeRecovery || energyRecovery || moraleRecovery || healthRecovery || stunRecovery || manaRecovery)
	{
		_lstSummary->addRow(1, "");
		_lstSummary->addRow(1, tr("recovery").c_str());
		if (timeRecovery)
			_lstSummary->addRow(1, tr("time").c_str());
		if (energyRecovery)
			_lstSummary->addRow(1, tr("energy").c_str());
		if (moraleRecovery)
			_lstSummary->addRow(1, tr("morale").c_str());
		if (healthRecovery)
			_lstSummary->addRow(1, tr("health").c_str());
		if (stunRecovery)
			_lstSummary->addRow(1, tr("stun").c_str());
		if (manaRecovery)
			_lstSummary->addRow(1, tr("mana").c_str());
	}
}

/**
 *
 */
SoldierBonusState::~SoldierBonusState()
{

}

/**
 * Toggles Summary view.
 * @param action Pointer to an action.
 */
void SoldierBonusState::btnSummaryClick(Action*)
{
	_lstBonuses->setVisible(!_btnSummary->getPressed());
	_lstSummary->setVisible(_btnSummary->getPressed());
}

/**
 * Returns to the previous screen.
 * @param action Pointer to an action.
 */
void SoldierBonusState::btnCancelClick(Action *)
{
	_game->popState();
}

/**
 * Shows corresponding Stats for Nerds article.
 * @param action Pointer to an action.
 */
void SoldierBonusState::btnQuickSearchToggle(Action *action)
{
	if (_btnQuickSearch->getVisible())
	{
		_btnQuickSearch->setText("");
		_btnQuickSearch->setVisible(false);
		btnQuickSearchApply(action);
	}
	else
	{
		_btnQuickSearch->setVisible(true);
		_btnQuickSearch->setFocus(true);
	}
}

void SoldierBonusState::btnQuickSearchApply(Action *)
{
	fillBonusesList();
}

void SoldierBonusState::fillBonusesList()
{
	std::string searchString = _btnQuickSearch->getText();
	Unicode::upperCase(searchString);

	Soldier *s = _base ? _base->getSoldiers()->at(_soldier) : _game->getSavedGame()->getDeadSoldiers()->at(_soldier);
	const auto& prevTransformations = s->getPreviousTransformations();
	_bonuses.clear();
	_bonusTransformations.clear();
	_lstBonuses->clearList();
	std::vector<std::pair<std::string, std::string>> trItems, regularItems;
	std::unordered_set<std::string> addedTransformations;
	for (auto bonusRule : *s->getBonuses(nullptr))
	{
		bool match = searchString.empty();
		if (!match)
		{
			std::ostringstream blob;
			blob << tr(bonusRule->getName()) << " " << bonusRule->getName();
			const UnitStats *st = bonusRule->getStats();
			if (st->tu != 0) blob << " " << tr("STR_TIME_UNITS") << " " << tr("STR_TIME_UNITS_ABBREVIATION");
			if (st->stamina != 0) blob << " " << tr("STR_STAMINA") << " " << tr("STR_STAMINA_ABBREVIATION");
			if (st->health != 0) blob << " " << tr("STR_HEALTH") << " " << tr("STR_HEALTH_ABBREVIATION");
			if (st->bravery != 0) blob << " " << tr("STR_BRAVERY") << " " << tr("STR_BRAVERY_ABBREVIATION");
			if (st->reactions != 0) blob << " " << tr("STR_REACTIONS") << " " << tr("STR_REACTIONS_ABBREVIATION");
			if (st->firing != 0) blob << " " << tr("STR_FIRING_ACCURACY") << " " << tr("STR_FIRING_ACCURACY_ABBREVIATION");
			if (st->throwing != 0) blob << " " << tr("STR_THROWING_ACCURACY") << " " << tr("STR_THROWING_ACCURACY_ABBREVIATION");
			if (st->melee != 0) blob << " " << tr("STR_MELEE_ACCURACY") << " " << tr("STR_MELEE_ACCURACY_ABBREVIATION");
			if (st->strength != 0) blob << " " << tr("STR_STRENGTH") << " " << tr("STR_STRENGTH_ABBREVIATION");
			if (st->mana != 0) blob << " " << tr("STR_MANA_POOL") << " " << tr("STR_MANA_ABBREVIATION");
			if (st->psiStrength != 0) blob << " " << tr("STR_PSIONIC_STRENGTH") << " " << tr("STR_PSIONIC_STRENGTH_ABBREVIATION");
			if (st->psiSkill != 0) blob << " " << tr("STR_PSIONIC_SKILL") << " " << tr("STR_PSIONIC_SKILL_ABBREVIATION");

			if (bonusRule->getFrontArmor() != 0) blob << " " << tr("STR_FRONT_ARMOR_UC");
			if (bonusRule->getLeftSideArmor() != 0) blob << " " << tr("STR_LEFT_ARMOR_UC");
			if (bonusRule->getRightSideArmor() != 0) blob << " " << tr("STR_RIGHT_ARMOR_UC");
			if (bonusRule->getRearArmor() != 0) blob << " " << tr("STR_REAR_ARMOR_UC");
			if (bonusRule->getUnderArmor() != 0) blob << " " << tr("STR_UNDER_ARMOR_UC");

			if (bonusRule->getVisibilityAtDark() != 0) blob << " " << tr("visibilityAtDark");
			if (bonusRule->getVisibilityAtDay() != 0) blob << " " << tr("visibilityAtDay");
			if (bonusRule->getPsiVision() != 0) blob << " " << tr("psiVision");
			if (bonusRule->getVisibilityThroughSmoke() != 0) blob << " " << tr("heatVision");
			if (bonusRule->getVisibilityThroughFire() != 0) blob << " " << tr("visibilityThroughFire");

			if (bonusRule->getTimeRecoveryRaw()->isModded()) blob << " " << tr("time") << " " << tr("STR_TIME_UNITS");
			if (bonusRule->getEnergyRecoveryRaw()->isModded()) blob << " " << tr("energy") << " " << tr("STR_STAMINA");
			if (bonusRule->getMoraleRecoveryRaw()->isModded()) blob << " " << tr("morale") << " " << tr("STR_MORALE");
			if (bonusRule->getHealthRecoveryRaw()->isModded()) blob << " " << tr("health") << " " << tr("STR_HEALTH");
			if (bonusRule->getStunRegenerationRaw()->isModded()) blob << " " << tr("stun");
			if (bonusRule->getManaRecoveryRaw()->isModded()) blob << " " << tr("mana") << " " << tr("STR_MANA_POOL");

			std::string upperBlob = blob.str();
			Unicode::upperCase(upperBlob);
			if (upperBlob.find(searchString) != std::string::npos)
			{
				match = true;
			}
		}
		if (match)
		{
			std::string linkedTransformation;
			for (const auto& prevTr : prevTransformations)
			{
				const auto* trRule = _game->getMod()->getSoldierTransformation(prevTr.first, false);
				if (trRule && (trRule->getName() == bonusRule->getName() ||
					(trRule->getSoldierBonus() && trRule->getSoldierBonus() == bonusRule)))
				{
					linkedTransformation = trRule->getName();
					break;
				}
			}
			if (!linkedTransformation.empty())
			{
				trItems.emplace_back(bonusRule->getName(), linkedTransformation);
				addedTransformations.insert(linkedTransformation);
			}
			else
				regularItems.emplace_back(bonusRule->getName(), "");
		}
	}
	for (const auto& prevTr : prevTransformations)
	{
		const auto* trRule = _game->getMod()->getSoldierTransformation(prevTr.first, false);
		if (!trRule || addedTransformations.count(trRule->getName()))
			continue;
		bool match = searchString.empty();
		if (!match)
		{
			std::string upperName = tr(trRule->getName());
			Unicode::upperCase(upperName);
			if (upperName.find(searchString) != std::string::npos)
				match = true;
		}
		if (match)
		{
			trItems.emplace_back(trRule->getName(), trRule->getName());
			addedTransformations.insert(trRule->getName());
		}
	}

	Uint8 trColor = _lstBonuses->getSecondaryColor();
	if (trColor == 0)
	{
		if (auto *el = _game->getMod()->getInterface("soldierBonus")->getElement("list"))
			trColor = el->border;
	}
	int row = 0;
	for (const auto& item : trItems)
	{
		_bonuses.push_back(item.first);
		_bonusTransformations.push_back(item.second);
		_lstBonuses->addRow(1, tr(item.first).c_str());
		if (trColor != 0)
			_lstBonuses->setRowColor(row, trColor);
		++row;
	}
	for (const auto& item : regularItems)
	{
		_bonuses.push_back(item.first);
		_bonusTransformations.push_back(item.second);
		_lstBonuses->addRow(1, tr(item.first).c_str());
		++row;
	}
}

void SoldierBonusState::lstBonusesClick(Action *action)
{
	size_t sel = _lstBonuses->getSelectedRow();
	if (sel >= _bonuses.size()) return;

	if (_game->isRightClick(action, true))
	{
		if (sel < _bonusTransformations.size() && !_bonusTransformations[sel].empty())
		{
			_game->pushState(new TransformationTreeViewerState(_bonusTransformations[sel], TRTV_TRANSFORMATION));
		}
		return;
	}

	std::string articleId = _bonuses[sel];
	_game->pushState(new StatsForNerdsState(UFOPAEDIA_TYPE_UNKNOWN, articleId, false, false, false));
}

}
