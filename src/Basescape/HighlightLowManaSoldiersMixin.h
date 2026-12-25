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
#pragma once
#include <optional>
#include "../Engine/State.h"
#include "../Engine/Game.h"
#include "../Engine/Options.h"
#include "../Interface/TextList.h"
#include "../Mod/Mod.h"
#include "../Savegame/SavedGame.h"
#include "../Savegame/Soldier.h"

namespace OpenXcom
{

/**
 * Mixin for soldier list states: sets the color of a list row and,
 * if the mana feature is unlocked and the option is enabled,
 * highlights the name/rank cell of soldiers with low mana.
 */
template<typename StateType = State>
class HighlightLowManaSoldiersMixin : public StateType
{
protected:
	void setListRowColor(TextList &list, size_t row, Uint8 color, const Soldier &soldier)
	{
		list.setRowColor(row, color);

		const auto mode = static_cast<Options::HighlightLowManaSoldiersMode>(Options::oxceHighlightLowManaSoldiersMode);
		if (mode == Options::HighlightLowManaSoldiersMode::None)
			return;
		if (!StateType::_game->getSavedGame()->isManaUnlocked(StateType::_game->getMod()))
			return;

		const std::optional<Uint8> missingManaColor = soldier.getMissingManaColorForState();
		if (!missingManaColor)
			return;

		if (mode == Options::HighlightLowManaSoldiersMode::Name)
			list.setCellColor(row, 0, *missingManaColor);
		else if (mode == Options::HighlightLowManaSoldiersMode::Rank)
			list.setCellColor(row, 1, *missingManaColor);
	}
};

}
