import re
from pathlib import Path


def root_dir():
    for d in [Path(__file__).resolve().parent, Path.cwd(), Path.cwd().parent]:
        if (d / "src/Basescape/PurchaseState.cpp").is_file():
            return d
    raise FileNotFoundError("Корень репозитория не найден")


def edit(p: Path, fn):
    raw = p.read_bytes()
    nl = "\r\n" if b"\r\n" in raw else "\n"
    txt = raw.decode("utf-8").replace("\r\n", "\n")
    res = fn(txt)
    if res != txt:
        p.write_bytes(res.replace("\n", nl).encode("utf-8"))
        print("[OK]", p.name)


def fix_purchase_cpp(t):
    t = re.sub(r"\n\tif \(!_parent\) for \(int idx = 0; idx < 8; \+\+idx\)[^\n]*", "", t)
    old = '\tif (s_pRest) { s_pRest = false; auto it = std::find(_cats.begin(), _cats.end(), s_pCat); if (it != _cats.end()) _cbxCategory->setSelected(std::distance(_cats.begin(), it)); if (!s_pSrch.empty()) { _btnQuickSearch->setText(s_pSrch); _btnQuickSearch->setVisible(true); } }'
    t = t.replace(old + "\n" + old, old)
    h = """void PurchaseState::handle(Action *action)
{
	if (!_btnQuickSearch->isFocused() && _parent == nullptr && action->getDetails()->type == SDL_KEYDOWN)
	{
		SDLKey bk[] = {Options::keyBaseSelect1, Options::keyBaseSelect2, Options::keyBaseSelect3, Options::keyBaseSelect4, Options::keyBaseSelect5, Options::keyBaseSelect6, Options::keyBaseSelect7, Options::keyBaseSelect8};
		SDLKey kp[] = {SDLK_KP1, SDLK_KP2, SDLK_KP3, SDLK_KP4, SDLK_KP5, SDLK_KP6, SDLK_KP7, SDLK_KP8};
		int key = action->getDetails()->key.keysym.sym;
		auto *bases = _game->getSavedGame()->getBases();
		for (size_t i = 0; i < std::min(bases->size(), (size_t)8); ++i)
		{
			if ((bk[i] != SDLK_UNKNOWN && key == bk[i]) || key == (SDLK_1 + (int)i) || key == kp[i])
			{
				if (bases->at(i) != _base)
				{
					s_pCat = _cats[_cbxCategory->getSelected()];
					s_pSrch = _btnQuickSearch->getText();
					s_pRest = true;
					Game *g = _game;
					Base *b = bases->at(i);
					const RuleItem *pre = _preselectItem;
					g->getSavedGame()->setSelectedBase(i);
					g->popState();
					g->pushState(new PurchaseState(b, nullptr, pre));
				}
				return;
			}
		}
	}
	TouchState::handle(action);
}"""
    t = re.sub(r"void PurchaseState::handle\(Action \*action\).*?\n\}\n", h + "\n", t, count=1, flags=re.DOTALL)
    return re.sub(r"\n*void PurchaseState::keyBaseClick\(Action \*action\).*?\n\}\n", "\n", t, flags=re.DOTALL)


def fix_sell_cpp(t):
    t = re.sub(r"\n\tif \(_debriefingState == 0\) for \(int idx = 0; idx < 8; \+\+idx\)[^\n]*", "", t)
    old = '\tif (s_sRest) { s_sRest = false; auto it = std::find(_cats.begin(), _cats.end(), s_sCat); if (it != _cats.end()) _cbxCategory->setSelected(std::distance(_cats.begin(), it)); if (!s_sSrch.empty()) { _btnQuickSearch->setText(s_sSrch); _btnQuickSearch->setVisible(true); } _currentSort = s_sSort; }'
    t = t.replace(old + "\n" + old, old)
    h = """void SellState::handle(Action *action)
{
	if (!_btnQuickSearch->isFocused() && _debriefingState == 0 && action->getDetails()->type == SDL_KEYDOWN)
	{
		SDLKey bk[] = {Options::keyBaseSelect1, Options::keyBaseSelect2, Options::keyBaseSelect3, Options::keyBaseSelect4, Options::keyBaseSelect5, Options::keyBaseSelect6, Options::keyBaseSelect7, Options::keyBaseSelect8};
		SDLKey kp[] = {SDLK_KP1, SDLK_KP2, SDLK_KP3, SDLK_KP4, SDLK_KP5, SDLK_KP6, SDLK_KP7, SDLK_KP8};
		int key = action->getDetails()->key.keysym.sym;
		auto *bases = _game->getSavedGame()->getBases();
		for (size_t i = 0; i < std::min(bases->size(), (size_t)8); ++i)
		{
			if ((bk[i] != SDLK_UNKNOWN && key == bk[i]) || key == (SDLK_1 + (int)i) || key == kp[i])
			{
				if (bases->at(i) != _base)
				{
					s_sCat = _cats[_cbxCategory->getSelected()];
					s_sSrch = _btnQuickSearch->getText();
					s_sSort = _currentSort;
					s_sRest = true;
					Game *g = _game;
					Base *b = bases->at(i);
					OptionsOrigin orig = _origin;
					g->getSavedGame()->setSelectedBase(i);
					g->popState();
					g->pushState(new SellState(b, nullptr, orig));
				}
				return;
			}
		}
	}
	TouchState::handle(action);
}"""
    t = re.sub(r"void SellState::handle\(Action \*action\).*?\n\}\n", h + "\n", t, count=1, flags=re.DOTALL)
    return re.sub(r"\n*void SellState::keyBaseClick\(Action \*action\).*?\n\}\n", "\n", t, flags=re.DOTALL)


def fix_sg_h(t):
    if "_safeToSellMod" in t:
        return t
    add = (
        "\tScriptValues<SavedGame> _scriptValues;\n"
        "\tmutable const Mod *_safeToSellMod = nullptr;\n"
        "\tmutable size_t _safeToSellDisc = (size_t)-1, _safeToSellHash = (size_t)-1;\n"
        "\tmutable std::set<const RuleItem*> _safeToSellUnsafe, _safeToSellTrophies;\n"
    )
    return t.replace("\tScriptValues<SavedGame> _scriptValues;\n", add, 1)


def fix_sg_cpp(t):
    fn = """bool SavedGame::isSafeToSell(const RuleItem* item, const Mod* mod) const
{
	if (!item || !mod) return false;
	if (item->getSafeToSell() == 0) return false;
	if (item->getSafeToSell() == 1) return true;
	size_t h = 0;
	for (const auto* d : _discovered)
		h ^= std::hash<const void*>{}(d) + 0x9e3779b9 + (h << 6) + (h >> 2);
	for (const auto* b : _bases)
		for (const auto* r : b->getResearch())
			if (r->getRules() && r->getRules()->needItem() && r->getRules()->getNeededItem())
				h ^= std::hash<const void*>{}(r->getRules()->getNeededItem()) + 0x9e3779b9 + (h << 6) + (h >> 2);
	for (const auto& st : _researchRuleStatus)
		if (st.second == RuleResearch::RESEARCH_STATUS_DISABLED)
			h ^= std::hash<std::string>{}(st.first) + 0x9e3779b9 + (h << 6) + (h >> 2);
	if (_safeToSellMod != mod || _safeToSellDisc != _discovered.size() || _safeToSellHash != h)
	{
		_safeToSellMod = mod;
		_safeToSellDisc = _discovered.size();
		_safeToSellHash = h;
		_safeToSellUnsafe.clear();
		_safeToSellTrophies.clear();
		for (const auto& p : mod->getResearchMap())
		{
			const RuleResearch *r = p.second;
			if (r->needItem() && r->getNeededItem())
			{
				const RuleItem *it = r->getNeededItem();
				if (r->destroyItem()) _safeToSellTrophies.insert(it);
				if (isResearchRuleStatusDisabled(p.first)) continue;
				bool hasR = !r->getGetOneFree().empty() || !r->getGetOneFreeProtected().empty() || !r->getUnlocked().empty();
				bool left = hasUndiscoveredGetOneFree(r, false) || hasUndiscoveredProtectedUnlock(r);
				if (isResearched(r, false)) { if (left) _safeToSellUnsafe.insert(it); }
				else if (!(hasR && !left && r->getSpawnedItem().empty() && r->getSpawnedItemList().empty() && r->getSpawnedEvent().empty() && r->getIncreaseCounter().empty() && r->getDecreaseCounter().empty()))
					_safeToSellUnsafe.insert(it);
			}
		}
		for (const auto* b : _bases)
			for (const auto* r : b->getResearch())
				if (r->getRules() && r->getRules()->needItem() && r->getRules()->getNeededItem())
					_safeToSellUnsafe.insert(r->getRules()->getNeededItem());
		for (const auto& m : mod->getManufactureList())
			if (const auto* x = mod->getManufacture(m, false))
				for (const auto& q : x->getRequiredItems())
					_safeToSellUnsafe.insert(q.first);
		for (const auto& t : mod->getSoldierTransformationList())
			if (const auto* x = mod->getSoldierTransformation(t, false))
				for (const auto& q : x->getRequiredItems())
					if (const auto* it = mod->getItem(q.first, false))
						_safeToSellUnsafe.insert(it);
		for (const auto& f : mod->getBaseFacilitiesList())
			if (const auto* x = mod->getBaseFacility(f, false))
				for (const auto& q : x->getBuildCostItems())
					if (const auto* it = mod->getItem(q.first, false))
						_safeToSellUnsafe.insert(it);
	}
	BattleType bt = item->getBattleType();
	if (bt != BT_NONE && bt != BT_CORPSE && !(bt == BT_FLARE && item->getFuseTimerType() == BFT_NONE && item->getPower() == 0 && !item->isDamageTypeSet() && item->getSpecialType() == -1 && _safeToSellTrophies.count(item) && item->getRequirements().empty())) return false;
	if (mod->isArmorStorageItem(item) || mod->isCraftWeaponStorageItem(item) || item->getVehicleUnit() != nullptr) return false;
	if (item->getSize() < 0 || item->getMonthlySalary() != 0 || item->getMonthlyMaintenance() != 0) return false;
	return _safeToSellUnsafe.count(item) == 0;
}"""
    res, n = re.subn(r"bool SavedGame::isSafeToSell\(const RuleItem\* item, const Mod\* mod\) const\n\{.*?\n\}", fn, t, count=1, flags=re.DOTALL)
    if not n:
        raise RuntimeError("isSafeToSell не найден")
    return res


def main():
    r = root_dir()
    rm_key = lambda t: re.sub(r"\n\tvoid keyBaseClick\(Action \*action\);", "", t)
    edit(r / "src/Basescape/PurchaseState.h", rm_key)
    edit(r / "src/Basescape/PurchaseState.cpp", fix_purchase_cpp)
    edit(r / "src/Basescape/SellState.h", rm_key)
    edit(r / "src/Basescape/SellState.cpp", fix_sell_cpp)
    edit(r / "src/Savegame/SavedGame.h", fix_sg_h)
    edit(r / "src/Savegame/SavedGame.cpp", fix_sg_cpp)
    old_py = r / "1.py"
    if old_py.is_file() and old_py.resolve() != Path(__file__).resolve():
        old_py.unlink()
        print("[OK] Удалён 1.py")
    print("Готово!")


if __name__ == "__main__":
    main()
