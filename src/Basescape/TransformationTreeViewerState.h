#pragma once
#include "../Engine/State.h"
#include <vector>
#include <string>
#include <unordered_set>
#include <tuple>

namespace OpenXcom
{
class TextButton; class Window; class Text; class TextList;
class RuleSoldierTransformation; class RuleSoldier; class TechTreeViewerState;

enum TrTVMode { TRTV_NONE, TRTV_TRANSFORMATION, TRTV_SOLDIER_TYPE };

class TransformationTreeViewerState : public State
{
private:
	TextButton *_btnOk;
	Window *_window;
	Text *_txtTitle, *_txtSelectedTopic;
	TextList *_lstLeft, *_lstRight;
	Uint8 _purple, _pink, _blue, _white, _gold, _grey;
	struct TTVColorTriad { Uint8 c1, c2, brd; };
	TTVColorTriad _cBlock, _cReqTransf, _cRem, _cMinSt, _cAllowSol, _cProdSol, _cSolBonus, _cBonusSt, _cClassSt, _cPrefix;
	TechTreeViewerState *_parentTechTree = nullptr;
	bool _closeAfterSelect = false;
	std::string _selectedTopic;
	TrTVMode _selectedFlag;
	std::vector<std::tuple<std::string, TrTVMode, size_t, size_t> > _history;
	std::vector<std::string> _leftTopics, _rightTopics;
	std::vector<int> _leftTypes, _rightTypes;
	std::unordered_set<std::string> _disabledResearch, _alreadyAvailableResearch, _alreadyAvailableTransformations;

	void initLists();
	void onSelectLeftTopic(Action *action);
	void onSelectRightTopic(Action *action);
	void openTarget(const std::string &topic, int targetType);
	Uint8 getResearchColor(const std::string &topic) const;
	bool isDiscoveredTransformation(const std::string &topic) const;
public:
	TransformationTreeViewerState(const RuleSoldierTransformation *t);
	TransformationTreeViewerState(const RuleSoldier *s);
	TransformationTreeViewerState(const std::string &topic, TrTVMode mode, TechTreeViewerState *parentTechTree = nullptr);
	~TransformationTreeViewerState();
	void init() override;
	void btnOkClick(Action *action);
	void btnBackClick(Action *action);
	void btnNewClick(Action *action);
};
}
