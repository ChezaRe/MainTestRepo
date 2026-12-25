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
#include "CraftErrorState.h"
#include "../Engine/Game.h"
#include "../Mod/Mod.h"
#include "../Mod/RuleInterface.h"
#include "../Mod/RuleItem.h"
#include "../Interface/TextButton.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "GeoscapeState.h"
#include "Globe.h"
#include "../Savegame/Target.h"
#include "../Savegame/Base.h"
#include "../Basescape/ManufactureResourceState.h"
#include "../Engine/Action.h"
#include "../Engine/Font.h"
#include "../Engine/Unicode.h"
#include "../Engine/Options.h"
#include <cmath>
#include <algorithm>
#include <vector>

namespace OpenXcom
{

/**
 * Initializes all the elements in a Craft Error window.
 * @param game Pointer to the core game.
 * @param state Pointer to the Geoscape state.
 * @param msg Error message.
 */
CraftErrorState::CraftErrorState(GeoscapeState *state, const std::string &msg, bool enableHotkeys, Target* centerOnTarget, Base *base, const RuleItem *missingItem, int missingQty) :
	_state(state), _centerOnTarget(centerOnTarget), _base(base), _missingItem(missingItem), _missingQty(missingQty)
{
	_screen = false;

	// Create objects
	_window = new Window(this, 256, 160, 32, 20, POPUP_BOTH);
	_btnOk = new TextButton(100, 18, _state ? 48 : 110, 150);
	_btnOk5Secs = new TextButton(100, 18, 172, 150);
	_txtMessage = new Text(246, 96, 37, 42);

	// Set palette
	setInterface("craftError");

	add(_window, "window", "craftError");
	add(_btnOk, "button", "craftError");
	add(_btnOk5Secs, "button", "craftError");
	add(_txtMessage, "text1", "craftError");

	centerAllSurfaces();

	// Set up objects
	setWindowBackground(_window, "craftError");

	_btnOk->setText(tr("STR_OK"));
	_btnOk->onMouseClick((ActionHandler)&CraftErrorState::btnOkClick);
	if (enableHotkeys)
	{
		_btnOk->onKeyboardPress((ActionHandler)&CraftErrorState::btnOkClick, Options::keyCancel);
		if (!_state)
		{
			_btnOk->onKeyboardPress((ActionHandler)&CraftErrorState::btnOkClick, Options::keyOk);
		}
	}

	_btnOk5Secs->setText(tr(_game->isCtrlPressed() ? "STR_OK_FREEZE" : "STR_OK_5_SECONDS"));
	_btnOk5Secs->onMouseClick((ActionHandler)&CraftErrorState::btnOk5SecsClick);
	_btnOk5Secs->onKeyboardPress((ActionHandler)&CraftErrorState::toggleCtrl, SDLK_LCTRL);
	_btnOk5Secs->onKeyboardRelease((ActionHandler)&CraftErrorState::toggleCtrl, SDLK_LCTRL);
	_btnOk5Secs->onKeyboardPress((ActionHandler)&CraftErrorState::toggleCtrl, SDLK_RCTRL);
	_btnOk5Secs->onKeyboardRelease((ActionHandler)&CraftErrorState::toggleCtrl, SDLK_RCTRL);
	if (enableHotkeys && _state)
	{
		_btnOk5Secs->onKeyboardPress((ActionHandler)&CraftErrorState::btnOk5SecsClick, Options::keyOk);
	}
	_btnOk5Secs->setVisible(_state != 0);

	_txtMessage->setAlign(ALIGN_CENTER);
	_txtMessage->setVerticalAlign(ALIGN_MIDDLE);
	_txtMessage->setBig();
	_txtMessage->setWordWrap(true);
	Uint8 altColor = _game->getMod()->getInterface("craftError")->getElement("text1")->color2;
	if (altColor == _txtMessage->getColor() || altColor == 0)
	{
		altColor = _game->getMod()->getInterface("craftError")->getElement("window")->color;
	}
	_txtMessage->setSecondaryColor(altColor);
	if (_base && _missingItem)
	{
		_txtMessage->onMouseClick((ActionHandler)&CraftErrorState::txtMessageClick);
	}
	_txtMessage->setText(msg);
}

/**
 *
 */
CraftErrorState::~CraftErrorState()
{

}

/**
 * Closes the window.
 * @param action Pointer to an action.
 */
void CraftErrorState::btnOkClick(Action *)
{
	_game->popState();
}

/**
 * Closes the window.
 * @param action Pointer to an action.
 */
void CraftErrorState::btnOk5SecsClick(Action *)
{
	_state->timerReset();
	if (_game->isCtrlPressed()) { _state->setManualPause(true); }
	if (_centerOnTarget)
	{
		_state->getGlobe()->center(_centerOnTarget->getLongitude(), _centerOnTarget->getLatitude());
	}
	_game->popState();
}

/**
 * Toggles OK 5 Secs button text on CTRL.
 * @param action Pointer to an action.
 */
void CraftErrorState::toggleCtrl(Action *)
{
	_btnOk5Secs->setText(tr(_game->isCtrlPressed() ? "STR_OK_FREEZE" : "STR_OK_5_SECONDS"));
}

/**
 * Opens the resource overview / transfer / purchase / manufacture screen
 * when clicking on the missing resource name inside the message text.
 * @param action Pointer to an action.
 */
void CraftErrorState::txtMessageClick(Action *action)
{
	if (!_base || !_missingItem)
	{
		return;
	}

	Font *font = _txtMessage->getFont();
	if (!font)
	{
		return;
	}

	std::string rawText = _txtMessage->getText();
	std::string resName = tr(_missingItem->getType());
	if (resName.empty())
	{
		return;
	}

	std::string flippedRes = std::string(1, Unicode::TOK_COLOR_FLIP) + resName + Unicode::TOK_COLOR_FLIP;
	size_t targetPos = rawText.find(flippedRes);
	size_t targetLen = flippedRes.size();
	if (targetPos == std::string::npos)
	{
		targetPos = rawText.find(resName);
		targetLen = resName.size();
	}
	if (targetPos == std::string::npos)
	{
		return;
	}

	auto calcWidthU32 = [&](const std::u32string &u32, size_t start, size_t count) -> int
	{
		int w = 0;
		size_t end = std::min(u32.size(), start + count);
		for (size_t i = start; i < end; ++i)
		{
			char32_t ch = u32[i];
			if (ch == Unicode::TOK_COLOR_FLIP)
				continue;
			w += font->getCharSize(ch).w;
		}
		return w;
	};

	std::u32string u32 = Unicode::convUtf8ToUtf32(rawText);
	size_t u32TargetStart = Unicode::convUtf8ToUtf32(rawText.substr(0, targetPos)).size();
	size_t u32TargetEnd = u32TargetStart + Unicode::convUtf8ToUtf32(rawText.substr(targetPos, targetLen)).size();

	int maxWidth = _txtMessage->getWidth();
	std::vector<std::pair<size_t, size_t>> lines;
	size_t lineStart = 0;
	size_t lastSpace = std::string::npos;
	int curWidth = 0;

	for (size_t i = 0; i < u32.size(); ++i)
	{
		char32_t ch = u32[i];
		if (ch == U'\n')
		{
			lines.push_back({lineStart, i - lineStart});
			lineStart = i + 1;
			lastSpace = std::string::npos;
			curWidth = 0;
			continue;
		}
		if (ch == Unicode::TOK_COLOR_FLIP)
		{
			continue;
		}
		if (ch == U' ')
		{
			lastSpace = i;
		}
		int cw = font->getCharSize(ch).w;
		if (curWidth + cw > maxWidth && i > lineStart)
		{
			if (lastSpace != std::string::npos && lastSpace >= lineStart)
			{
				lines.push_back({lineStart, lastSpace - lineStart});
				lineStart = lastSpace + 1;
				lastSpace = std::string::npos;
				curWidth = calcWidthU32(u32, lineStart, i - lineStart + 1);
			}
			else
			{
				lines.push_back({lineStart, i - lineStart});
				lineStart = i;
				curWidth = cw;
			}
		}
		else
		{
			curWidth += cw;
		}
	}
	lines.push_back({lineStart, u32.size() - lineStart});

	int relX = (int)std::floor(action->getAbsoluteXMouse() - _txtMessage->getX());
	int relY = (int)std::floor(action->getAbsoluteYMouse() - _txtMessage->getY());

	int lineHeight = font->getHeight() + font->getSpacing();
	int numLines = (int)lines.size();
	int totalTextHeight = numLines * font->getHeight() + std::max(0, numLines - 1) * font->getSpacing();
	int startY = (_txtMessage->getHeight() - totalTextHeight) / 2;

	bool hit = false;
	for (int idx = 0; idx < numLines; ++idx)
	{
		size_t lStart = lines[idx].first;
		size_t lEnd = lStart + lines[idx].second;

		size_t overlapStart = std::max(lStart, u32TargetStart);
		size_t overlapEnd = std::min(lEnd, u32TargetEnd);
		if (overlapStart < overlapEnd)
		{
			int lineWidth = calcWidthU32(u32, lStart, lEnd - lStart);
			int prefixWidth = calcWidthU32(u32, lStart, overlapStart - lStart);
			int wordWidth = calcWidthU32(u32, overlapStart, overlapEnd - overlapStart);

			int lineX = (maxWidth - lineWidth) / 2;
			int hitX1 = lineX + prefixWidth - 4;
			int hitX2 = lineX + prefixWidth + wordWidth + 4;
			int hitY1 = startY + idx * lineHeight - 3;
			int hitY2 = hitY1 + font->getHeight() + 6;

			if (relX >= hitX1 && relX <= hitX2 && relY >= hitY1 && relY <= hitY2)
			{
				hit = true;
				break;
			}
		}
	}

	if (hit)
	{
		_game->pushState(new ManufactureResourceState(_base, _missingItem, _missingQty));
	}
}

}
