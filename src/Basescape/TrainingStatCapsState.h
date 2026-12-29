#pragma once
#include "../Engine/State.h"

namespace OpenXcom
{
class Window;
class Text;
class TextButton;
class TextList;
class Soldier;

class TrainingStatCapsState : public State
{
private:
	Window *_window;
	Text *_txtTitle, *_txtStat, *_txtProgress;
	TextList *_lstStats;
	TextButton *_btnOk;
	const Soldier *_soldier;
	bool _includeBonuses;
public:
	TrainingStatCapsState(const Soldier *soldier, bool includeBonuses = false);
	~TrainingStatCapsState();
	void btnOkClick(Action *action);
};
}
