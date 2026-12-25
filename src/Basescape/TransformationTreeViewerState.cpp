#include "TransformationTreeViewerState.h"
#include "TechTreeViewerState.h"
#include "TechTreeSelectState.h"
#include "../Engine/Action.h"
#include "../Engine/Exception.h"
#include "../Engine/Game.h"
#include "../Engine/LocalizedText.h"
#include "../Engine/Options.h"
#include "../Engine/Unicode.h"
#include "../Interface/Window.h"
#include "../Interface/Text.h"
#include "../Interface/TextButton.h"
#include "../Interface/TextList.h"
#include "../Mod/Mod.h"
#include "../Mod/RuleInterface.h"
#include "../Mod/RuleResearch.h"
#include "../Mod/RuleSoldier.h"
#include "../Mod/RuleSoldierBonus.h"
#include "../Mod/RuleSoldierTransformation.h"
#include "../Savegame/SavedGame.h"
#include <sstream>

namespace OpenXcom
{
enum TrLinkType { TRL_NONE = 0, TRL_TRANSF, TRL_SOLDIER, TRL_RESEARCH, TRL_BASE_FUNC, TRL_ITEM };

TransformationTreeViewerState::TransformationTreeViewerState(const RuleSoldierTransformation *t)
	: TransformationTreeViewerState(t ? t->getName() : "", t ? TRTV_TRANSFORMATION : TRTV_NONE) {}
TransformationTreeViewerState::TransformationTreeViewerState(const RuleSoldier *s)
	: TransformationTreeViewerState(s ? s->getType() : "", s ? TRTV_SOLDIER_TYPE : TRTV_NONE) {}

TransformationTreeViewerState::TransformationTreeViewerState(const std::string &topic, TrTVMode mode, TechTreeViewerState *parentTechTree)
	: _parentTechTree(parentTechTree), _selectedTopic(topic), _selectedFlag(mode)
{
	_window = new Window(this, 320, 200, 0, 0);
	_txtTitle = new Text(304, 17, 8, 7);
	_txtSelectedTopic = new Text(304, 9, 8, 24);
	_lstLeft = new TextList(132, 128, 8, 40);
	_lstRight = new TextList(132, 128, 164, 40);
	_btnOk = new TextButton(304, 16, 8, 176);

	setInterface("techTreeViewer");
	auto *ui = _game->getMod()->getInterface("techTreeViewer");
	_purple = ui->getElement("list")->color;
	_pink = ui->getElement("list")->color2;
	_blue = ui->getElement("list")->border;
	_white = ui->getElement("listExtended")->color;
	_gold = ui->getElement("listExtended")->color2;
	_grey = ui->getElement("listExtended")->border;

	_cBlock = {_grey, _blue, _grey}; _cReqTransf = {_white, _blue, _pink};
	_cRem = {_gold, _blue, _gold}; _cMinSt = {_white, _blue, _white};
	_cAllowSol = {_white, _blue, _white}; _cProdSol = {_gold, _blue, _gold};
	_cSolBonus = {_gold, _blue, _gold}; _cBonusSt = {_gold, _gold, _gold};
	_cClassSt = {_white, _blue, _white}; _cPrefix = {_white, _pink, _pink};

	auto ld = [&](const char *id, TTVColorTriad &trd) {
		try { if (auto *el = ui->getElement(id)) {
			if (el->color) trd.c1 = el->color; if (el->color2) trd.c2 = el->color2; if (el->border) trd.brd = el->border;
		} } catch (Exception &) {}
	};
	ld("transfBlock", _cBlock); ld("transfRequired", _cReqTransf); ld("transfRemoves", _cRem);
	ld("transfMinStats", _cMinSt); ld("transfAllowedSoldier", _cAllowSol); ld("transfProducedSoldier", _cProdSol);
	ld("transfSoldierBonus", _cSolBonus); ld("transfBonusStats", _cBonusSt); ld("soldierClassStats", _cClassSt); ld("prefixTopics", _cPrefix);

	add(_window, "window", "techTreeViewer"); add(_txtTitle, "text", "techTreeViewer");
	add(_txtSelectedTopic, "text", "techTreeViewer"); add(_lstLeft, "list", "techTreeViewer");
	add(_lstRight, "list", "techTreeViewer"); add(_btnOk, "button", "techTreeViewer");
	centerAllSurfaces();
	setWindowBackground(_window, "techTreeViewer");

	_txtTitle->setBig(); _txtTitle->setAlign(ALIGN_CENTER);
	_txtTitle->setText(std::string(tr("STR_TRANSFORMATION_TREE_VIEWER")));

	for (auto *lst : {_lstLeft, _lstRight}) {
		lst->setColumns(1, 132); lst->setSelectable(true); lst->setBackground(_window); lst->setWordWrap(true);
	}
	_lstLeft->onMouseClick((ActionHandler)&TransformationTreeViewerState::onSelectLeftTopic);
	_lstRight->onMouseClick((ActionHandler)&TransformationTreeViewerState::onSelectRightTopic);

	_btnOk->setText(std::string(tr("STR_OK")));
	_btnOk->onMouseClick((ActionHandler)&TransformationTreeViewerState::btnOkClick);
	_btnOk->onKeyboardPress((ActionHandler)&TransformationTreeViewerState::btnOkClick, Options::keyCancel);
	_btnOk->onKeyboardPress((ActionHandler)&TransformationTreeViewerState::btnBackClick, SDLK_BACKSPACE);
	_btnOk->onKeyboardPress((ActionHandler)&TransformationTreeViewerState::btnNewClick, Options::keyToggleQuickSearch);

	for (auto *r : _game->getSavedGame()->getDiscoveredResearch()) _alreadyAvailableResearch.insert(r->getName());
	for (auto info : _game->getSavedGame()->getResearchRuleStatusRaw())
		if (info.second == RuleResearch::RESEARCH_STATUS_DISABLED)
			if (auto *rr = _game->getMod()->getResearch(info.first, false)) _disabledResearch.insert(rr->getName());
	for (auto &tName : _game->getMod()->getSoldierTransformationList()) {
		auto *tRule = _game->getMod()->getSoldierTransformation(tName);
		if (_game->getSavedGame()->isResearched(tRule->getRequiredResearch())) _alreadyAvailableTransformations.insert(tRule->getName());
	}
}

TransformationTreeViewerState::~TransformationTreeViewerState() {}
void TransformationTreeViewerState::init()
{
	State::init();
	if (_closeAfterSelect)
	{
		_closeAfterSelect = false;
		_game->popState();
		return;
	}
	initLists();
}
void TransformationTreeViewerState::btnOkClick(Action *) { _game->popState(); }

void TransformationTreeViewerState::btnNewClick(Action *)
{
	if (_parentTechTree)
	{
		_closeAfterSelect = true;
		_game->pushState(new TechTreeSelectState(_parentTechTree));
	}
	else
	{
		_game->popState();
		auto *ttv = new TechTreeViewerState();
		_game->pushState(ttv);
		_game->pushState(new TechTreeSelectState(ttv));
	}
}

void TransformationTreeViewerState::btnBackClick(Action *action)
{
	if (!_history.empty())
	{
		_selectedTopic = std::get<0>(_history.back()); _selectedFlag = std::get<1>(_history.back());
		size_t lS = std::get<2>(_history.back()), rS = std::get<3>(_history.back());
		_history.pop_back(); initLists(); _lstLeft->scrollTo(lS); _lstRight->scrollTo(rS);
	}
	else if (_parentTechTree)
	{
		_game->popState();
		_parentTechTree->btnNewClick(action);
	}
	else
	{
		_game->popState();
	}
}

Uint8 TransformationTreeViewerState::getResearchColor(const std::string &t) const {
	if (_disabledResearch.count(t)) return _grey;
	return _alreadyAvailableResearch.count(t) ? _purple : _pink;
}
bool TransformationTreeViewerState::isDiscoveredTransformation(const std::string &t) const {
	return _alreadyAvailableTransformations.count(t) > 0;
}

void TransformationTreeViewerState::initLists()
{
	std::ostringstream titleSs;
	if (_selectedFlag == TRTV_TRANSFORMATION) titleSs << "[Т] " << std::string(tr(_selectedTopic));
	else if (_selectedFlag == TRTV_SOLDIER_TYPE) titleSs << "[С] " << std::string(tr(_selectedTopic));
	_txtSelectedTopic->setText(tr("STR_TOPIC").arg(titleSs.str()));

	_leftTopics.clear(); _rightTopics.clear(); _leftTypes.clear(); _rightTypes.clear();
	_lstLeft->clearList(); _lstRight->clearList();

	auto addL = [&](const std::string &txt, Uint8 col, const std::string &id = "-", int tp = TRL_NONE) {
		int r = _lstLeft->getTexts(); _lstLeft->addRow(1, txt.c_str()); _lstLeft->setRowColor(r, col);
		_leftTopics.push_back(id); _leftTypes.push_back(tp);
	};
	auto addR = [&](const std::string &txt, Uint8 col, const std::string &id = "-", int tp = TRL_NONE) {
		int r = _lstRight->getTexts(); _lstRight->addRow(1, txt.c_str()); _lstRight->setRowColor(r, col);
		_rightTopics.push_back(id); _rightTypes.push_back(tp);
	};

	if (_selectedFlag == TRTV_TRANSFORMATION)
	{
		RuleSoldierTransformation *rule = _game->getMod()->getSoldierTransformation(_selectedTopic);
		if (!rule) return;
		if (!rule->getRequiredResearch().empty()) {
			addL(std::string(tr("STR_RESEARCH_REQUIRED")), _blue);
			for (auto *res : rule->getRequiredResearch())
				addL("  " + (std::string)tr(res->getName()), getResearchColor(res->getName()), res->getName(), TRL_RESEARCH);
		}
		if (rule->getRequiredBaseFuncs().any()) {
			addL(std::string(tr("STR_SERVICES_REQUIRED")), _blue);
			for (const auto &fn : _game->getMod()->getBaseFunctionNames(rule->getRequiredBaseFuncs()))
				addL("  " + std::string(tr(fn)), _gold, fn, TRL_BASE_FUNC);
		}
		if (!rule->getRequiredPreviousTransformations().empty()) {
			addL(std::string(tr("STR_REQUIRES")), _cReqTransf.c2);
			for (const auto &pT : rule->getRequiredPreviousTransformations())
				addL("  " + std::string(tr(pT)), isDiscoveredTransformation(pT) ? _cReqTransf.c1 : _cReqTransf.brd, pT, TRL_TRANSF);
		}
		if (!rule->getForbiddenPreviousTransformations().empty()) {
			addL(std::string(tr("STR_DISABLED_BY")), _cBlock.c2);
			for (const auto &fT : rule->getForbiddenPreviousTransformations())
				addL("  " + std::string(tr(fT)), isDiscoveredTransformation(fT) ? _cBlock.c1 : _cBlock.brd, fT, TRL_TRANSF);
		}
		if (!rule->getAllowedSoldierTypes().empty()) {
			addL(std::string(tr("STR_SOLDIER_CLASS_TYPE")), _cAllowSol.c2);
			for (const auto &sT : rule->getAllowedSoldierTypes())
				addL("  " + std::string(tr(sT)), _cAllowSol.c1, sT, TRL_SOLDIER);
		}
		const UnitStats &minS = rule->getRequiredMinStats();
		std::pair<const char*, int> rSt[] = {
			{"STR_TIME_UNITS_ABBREVIATION", minS.tu}, {"STR_STAMINA_ABBREVIATION", minS.stamina}, {"STR_HEALTH_ABBREVIATION", minS.health},
			{"STR_BRAVERY_ABBREVIATION", minS.bravery}, {"STR_REACTIONS_ABBREVIATION", minS.reactions}, {"STR_FIRING_ACCURACY_ABBREVIATION", minS.firing},
			{"STR_THROWING_ACCURACY_ABBREVIATION", minS.throwing}, {"STR_STRENGTH_ABBREVIATION", minS.strength},
			{"STR_PSIONIC_STRENGTH_ABBREVIATION", minS.psiStrength}, {"STR_PSIONIC_SKILL_ABBREVIATION", minS.psiSkill},
			{"STR_MELEE_ACCURACY_ABBREVIATION", minS.melee}, {"STR_MANA_ABBREVIATION", minS.mana}
		};
		bool hasMin = false; for (auto &s : rSt) if (s.second > 0) hasMin = true;
		if (hasMin) {
			addL(std::string(tr("STR_MIN_STATS")), _cMinSt.c2);
			for (auto &s : rSt) if (s.second > 0) addL("  " + std::string(tr(s.first)) + ": " + std::to_string(s.second), _cMinSt.c1);
		}
		if (!rule->getRequiredItems().empty()) {
			addL(std::string(tr("STR_MATERIALS_REQUIRED")), _blue);
			for (auto &it : rule->getRequiredItems()) addL("  " + std::string(tr(it.first)) + ": " + std::to_string(it.second), _white, it.first, TRL_ITEM);
		}

		std::vector<std::string> unlocksT, blocksT;
		for (const auto &oName : _game->getMod()->getSoldierTransformationList()) {
			auto *o = _game->getMod()->getSoldierTransformation(oName);
			for (const auto &r : o->getRequiredPreviousTransformations()) if (r == _selectedTopic) unlocksT.push_back(oName);
			for (const auto &f : o->getForbiddenPreviousTransformations()) if (f == _selectedTopic) blocksT.push_back(oName);
		}
		if (!unlocksT.empty()) {
			addR(std::string(tr("STR_REQUIRED_BY_TRANSFORMATIONS")), _cReqTransf.c2);
			for (const auto &u : unlocksT) addR("  " + std::string(tr(u)), isDiscoveredTransformation(u) ? _cReqTransf.c1 : _cReqTransf.brd, u, TRL_TRANSF);
		}
		if (!blocksT.empty()) {
			addR(std::string(tr("STR_DISABLES")), _blue);
			for (const auto &b : blocksT) addR("  " + std::string(tr(b)), _cBlock.c1, b, TRL_TRANSF);
		}
		if (!rule->getRemoveTransformations().empty()) {
			addR(std::string(tr("STR_REMOVES")), _cRem.c2);
			for (const auto &rem : rule->getRemoveTransformations()) addR("  " + std::string(tr(rem)), _cRem.c1, rem, TRL_TRANSF);
		}
		if (!Mod::isEmptyRuleName(rule->getProducedSoldierType())) {
			addR(std::string(tr("STR_SOLDIER_TYPE_PRODUSED")), _cProdSol.c2);
			addR("  " + (std::string)tr(rule->getProducedSoldierType()), _cProdSol.c1, rule->getProducedSoldierType(), TRL_SOLDIER);
		}
		if (!Mod::isEmptyRuleName(rule->getProducedItem())) {
			addR(std::string(tr("STR_ITEMS_PRODUCED")), _blue);
			addR("  " + (std::string)tr(rule->getProducedItem()), _white, rule->getProducedItem(), TRL_ITEM);
		}
		if (const auto *bonus = rule->getSoldierBonus()) {
			addR(std::string(tr("STR_SOLDIER_BONUS")), _cSolBonus.c2); addR("  " + (std::string)tr(bonus->getName()), _cSolBonus.c1);
			const UnitStats *bS = bonus->getStats();
			std::pair<const char*, int> bSt[] = {
				{"STR_TIME_UNITS_ABBREVIATION", bS->tu}, {"STR_STAMINA_ABBREVIATION", bS->stamina}, {"STR_HEALTH_ABBREVIATION", bS->health},
				{"STR_BRAVERY_ABBREVIATION", bS->bravery}, {"STR_REACTIONS_ABBREVIATION", bS->reactions}, {"STR_FIRING_ACCURACY_ABBREVIATION", bS->firing},
				{"STR_THROWING_ACCURACY_ABBREVIATION", bS->throwing}, {"STR_STRENGTH_ABBREVIATION", bS->strength},
				{"STR_PSIONIC_STRENGTH_ABBREVIATION", bS->psiStrength}, {"STR_PSIONIC_SKILL_ABBREVIATION", bS->psiSkill},
				{"STR_MELEE_ACCURACY_ABBREVIATION", bS->melee}, {"STR_MANA_ABBREVIATION", bS->mana},
				{"STR_FRONT_ARMOR_UC", bonus->getFrontArmor()}, {"STR_LEFT_ARMOR_UC", bonus->getLeftSideArmor()},
				{"STR_RIGHT_ARMOR_UC", bonus->getRightSideArmor()}, {"STR_REAR_ARMOR_UC", bonus->getRearArmor()}, {"STR_UNDER_ARMOR_UC", bonus->getUnderArmor()}
			};
			for (auto &st : bSt) if (st.second != 0)
				addR("   " + std::string(tr(st.first)) + ": " + (st.second > 0 ? "+" : "") + std::to_string(st.second), _cBonusSt.c1);
			if (bonus->getTimeRecoveryRaw()->isModded() || bonus->getEnergyRecoveryRaw()->isModded() ||
				bonus->getMoraleRecoveryRaw()->isModded() || bonus->getHealthRecoveryRaw()->isModded() ||
				bonus->getStunRegenerationRaw()->isModded() || bonus->getManaRecoveryRaw()->isModded())
			{
				std::ostringstream ss; ss << "   " << tr("recovery") << ":";
				if (bonus->getTimeRecoveryRaw()->isModded()) ss << " " << tr("time");
				if (bonus->getEnergyRecoveryRaw()->isModded()) ss << " " << tr("energy");
				if (bonus->getMoraleRecoveryRaw()->isModded()) ss << " " << tr("morale");
				if (bonus->getHealthRecoveryRaw()->isModded()) ss << " " << tr("health");
				if (bonus->getStunRegenerationRaw()->isModded()) ss << " " << tr("stun");
				if (bonus->getManaRecoveryRaw()->isModded()) ss << " " << tr("mana");
				addR(ss.str(), _cBonusSt.c1);
			}
			const auto &tv = bonus->getScriptValuesRaw().getValuesRaw();
			if (!tv.empty())
			{
				const auto &tn = _game->getMod()->getScriptGlobal()->getTagNames().at(ScriptParserBase::getArgType<ScriptTag<RuleSoldierBonus>>());
				for (size_t i = 0; i < tv.size(); ++i) if (tv[i] != 0)
				{
					std::ostringstream ss; ss << "   " << tr(tn.values[i].name.toString().substr(4));
					if (tv[i] != 1) ss << ": " << tv[i];
					addR(ss.str(), _white);
				}
			}
		}
		const UnitStats &fS = rule->getFlatOverallStatChange(), &pS = rule->getPercentOverallStatChange(), &gS = rule->getPercentGainedStatChange();
		struct TrD { const char *k; int f, p, g; } diffs[] = {
			{"STR_TIME_UNITS_ABBREVIATION", fS.tu, pS.tu, gS.tu}, {"STR_STAMINA_ABBREVIATION", fS.stamina, pS.stamina, gS.stamina},
			{"STR_HEALTH_ABBREVIATION", fS.health, pS.health, gS.health}, {"STR_BRAVERY_ABBREVIATION", fS.bravery, pS.bravery, gS.bravery},
			{"STR_REACTIONS_ABBREVIATION", fS.reactions, pS.reactions, gS.reactions}, {"STR_FIRING_ACCURACY_ABBREVIATION", fS.firing, pS.firing, gS.firing},
			{"STR_THROWING_ACCURACY_ABBREVIATION", fS.throwing, pS.throwing, gS.throwing}, {"STR_STRENGTH_ABBREVIATION", fS.strength, pS.strength, gS.strength},
			{"STR_PSIONIC_STRENGTH_ABBREVIATION", fS.psiStrength, pS.psiStrength, gS.psiStrength}, {"STR_PSIONIC_SKILL_ABBREVIATION", fS.psiSkill, pS.psiSkill, gS.psiSkill},
			{"STR_MELEE_ACCURACY_ABBREVIATION", fS.melee, pS.melee, gS.melee}, {"STR_MANA_ABBREVIATION", fS.mana, pS.mana, gS.mana}
		};
		bool any = false; for (auto &d : diffs) if (d.f || d.p || d.g) any = true;
		if (any) {
			addR(std::string(tr("STR_CLASS_STATS")), _blue);
			for (auto &d : diffs) if (d.f || d.p || d.g) {
				std::ostringstream ss; ss << "  " << std::string(tr(d.k)) << ":";
				if (d.f) ss << " " << (d.f > 0 ? "+" : "") << d.f;
				if (d.p) ss << " " << (d.p > 0 ? "+" : "") << d.p << "%";
				if (d.g) ss << " (" << (d.g > 0 ? "+" : "") << d.g << "%)";
				addR(ss.str(), _cBonusSt.c1);
			}
		}
	}

	else if (_selectedFlag == TRTV_SOLDIER_TYPE)
	{
		RuleSoldier *rule = _game->getMod()->getSoldier(_selectedTopic, false);
		if (!rule) return;
		if (!rule->getRequirements().empty()) {
			addL(std::string(tr("STR_RESEARCH_REQUIRED")), _blue);
			for (auto *res : rule->getRequirements()) addL("  " + (std::string)tr(res->getName()), getResearchColor(res->getName()), res->getName(), TRL_RESEARCH);
		}
		std::vector<std::string> prodT, allowT;
		for (const auto &trN : _game->getMod()->getSoldierTransformationList()) {
			auto *trR = _game->getMod()->getSoldierTransformation(trN);
			if (trR->getProducedSoldierType() == _selectedTopic) prodT.push_back(trN);
			for (const auto &a : trR->getAllowedSoldierTypes()) if (a == _selectedTopic) { allowT.push_back(trN); break; }
		}
		if (!prodT.empty()) {
			addL(std::string(tr("STR_PRODUCED_BY")), _blue);
			for (const auto &trN : prodT) addL("  [Т] " + std::string(tr(trN)), isDiscoveredTransformation(trN) ? _cPrefix.c1 : _cPrefix.c2, trN, TRL_TRANSF);
		}
		if (!allowT.empty()) {
			addR(std::string(tr("STR_REQUIRED_BY_TRANSFORMATIONS")), _blue);
			for (const auto &trN : allowT) addR("  [Т] " + std::string(tr(trN)), isDiscoveredTransformation(trN) ? _cPrefix.c1 : _cPrefix.c2, trN, TRL_TRANSF);
		}
		const UnitStats mn = rule->getMinStats(), mx = rule->getMaxStats(), cp = rule->getStatCaps();
		struct BSt { const char *k; int a, b, c; } bs[] = {
			{"STR_TIME_UNITS_ABBREVIATION", mn.tu, mx.tu, cp.tu}, {"STR_STAMINA_ABBREVIATION", mn.stamina, mx.stamina, cp.stamina},
			{"STR_HEALTH_ABBREVIATION", mn.health, mx.health, cp.health}, {"STR_BRAVERY_ABBREVIATION", mn.bravery, mx.bravery, cp.bravery},
			{"STR_REACTIONS_ABBREVIATION", mn.reactions, mx.reactions, cp.reactions}, {"STR_FIRING_ACCURACY_ABBREVIATION", mn.firing, mx.firing, cp.firing},
			{"STR_THROWING_ACCURACY_ABBREVIATION", mn.throwing, mx.throwing, cp.throwing}, {"STR_STRENGTH_ABBREVIATION", mn.strength, mx.strength, cp.strength},
			{"STR_PSIONIC_STRENGTH_ABBREVIATION", mn.psiStrength, mx.psiStrength, cp.psiStrength}, {"STR_PSIONIC_SKILL_ABBREVIATION", mn.psiSkill, mx.psiSkill, cp.psiSkill},
			{"STR_MELEE_ACCURACY_ABBREVIATION", mn.melee, mx.melee, cp.melee}, {"STR_MANA_ABBREVIATION", mn.mana, mx.mana, cp.mana}
		};
		addR(std::string(tr("STR_CLASS_STATS")), _cClassSt.c2);
		for (auto &s : bs) if (s.a || s.b || s.c)
			addR("  " + std::string(tr(s.k)) + ": " + std::to_string(s.a) + "-" + std::to_string(s.b) + " (" + std::to_string(s.c) + ")", _cClassSt.c1);
	}
}

void TransformationTreeViewerState::openTarget(const std::string &topic, int tp)
{
	if (tp == TRL_TRANSF || tp == TRL_SOLDIER) {
		_history.push_back(std::make_tuple(_selectedTopic, _selectedFlag, _lstLeft->getScroll(), _lstRight->getScroll()));
		_selectedTopic = topic; _selectedFlag = (tp == TRL_TRANSF) ? TRTV_TRANSFORMATION : TRTV_SOLDIER_TYPE;
		initLists();
	} else if (tp == TRL_RESEARCH || tp == TRL_BASE_FUNC || tp == TRL_ITEM) {
		TTVMode m = (tp == TRL_RESEARCH) ? TTV_RESEARCH : (tp == TRL_BASE_FUNC ? TTV_BASE_FUNC : TTV_ITEMS);
		auto *ttv = new TechTreeViewerState(); ttv->setSelectedTopic(topic, m, true); _game->pushState(ttv);
	}
}
void TransformationTreeViewerState::onSelectLeftTopic(Action *) {
	size_t i = _lstLeft->getSelectedRow(); if (i < _leftTypes.size() && _leftTypes[i] != TRL_NONE) openTarget(_leftTopics[i], _leftTypes[i]);
}
void TransformationTreeViewerState::onSelectRightTopic(Action *) {
	size_t i = _lstRight->getSelectedRow(); if (i < _rightTypes.size() && _rightTypes[i] != TRL_NONE) openTarget(_rightTopics[i], _rightTypes[i]);
}
}
