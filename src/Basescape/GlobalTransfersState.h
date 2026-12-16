#pragma once
/*
 * Copyright 2010-2026 OpenXcom Developers.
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
#include <vector>

namespace OpenXcom
{

class TextButton;
class Window;
class Text;
class TextList;
class Base;

/**
 * Global Transfers screen that provides overview
 * of all incoming transfers across all bases.
 */
class GlobalTransfersState : public State
{
private:
	TextButton *_btnOk;
	Window *_window;
	Text *_txtTitle, *_txtTotalTransfers, *_txtActiveBases, *_txtItem, *_txtQuantity, *_txtTimeLeft;
	TextList *_lstTransfers;

	std::vector<Base*> _bases;
	bool _openedFromBasescape;
public:
	/// Creates the GlobalTransfers state.
	GlobalTransfersState(bool openedFromBasescape = false);
	/// Cleans up the GlobalTransfers state.
	~GlobalTransfersState();
	/// Handler for clicking the OK button.
	void btnOkClick(Action *action);
	/// Handler for clicking the Transfers list.
	void onSelectBase(Action *action);
	/// Updates the transfers list.
	void init() override;
	/// Fills the list with Transfers from all bases.
	void fillTransfersList();
};

}
