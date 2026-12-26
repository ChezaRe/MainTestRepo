def p(f, a, b):
    s = open(f, encoding="utf-8").read()
    assert a in s, f + " not found"
    open(f, "w", encoding="utf-8").write(s.replace(a, b, 1))

p("src/Battlescape/Inventory.h",
  "bool useOnSelf();",
  "bool useOnSelf();\n\tbool trySwapItems(BattleItem *targetItem);")

old_drop_start = """\t\t// Drop item
\t\telse
\t\t{
\t\t\tint x = _selection->getX() + (RuleInventory::HAND_W - _selItem->getRules()->getInventoryWidth()) * RuleInventory::SLOT_W/2 + RuleInventory::SLOT_W/2,"""

new_drop_start = """\t\t// Drop item
\t\telse
\t\t{
\t\t\tif (_game->isShiftPressed())
\t\t\t{
\t\t\t\tint mx = (int)floor(action->getAbsoluteXMouse()) - getX();
\t\t\t\tint my = (int)floor(action->getAbsoluteYMouse()) - getY();
\t\t\t\tRuleInventory *mSlot = getSlotInPosition(&mx, &my);
\t\t\t\tif (mSlot != 0)
\t\t\t\t{
\t\t\t\t\tif (mSlot->getType() == INV_GROUND) mx += _groundOffset;
\t\t\t\t\tBattleItem *target = _selUnit->getItem(mSlot, mx, my);
\t\t\t\t\tif (target != 0 && target != _selItem && (!target->isWeaponWithAmmo() || target->getRules()->getSlotForAmmo(_selItem->getRules()) == -1))
\t\t\t\t\t{
\t\t\t\t\t\ttrySwapItems(target);
\t\t\t\t\t\tInteractiveSurface::mouseClick(action, state);
\t\t\t\t\t\treturn;
\t\t\t\t\t}
\t\t\t\t}
\t\t\t}
\t\t\tint x = _selection->getX() + (RuleInventory::HAND_W - _selItem->getRules()->getInventoryWidth()) * RuleInventory::SLOT_W/2 + RuleInventory::SLOT_W/2,"""

p("src/Battlescape/Inventory.cpp", old_drop_start, new_drop_start)

swap_code = """
bool Inventory::trySwapItems(BattleItem *target)
{
	if (!_selItem || !target || _selItem == target || target->getRules()->isFixed())
	{
		return false;
	}

	const RuleInventory *slotA = _selItem->getSlot();
	const RuleInventory *slotB = target->getSlot();
	if (!slotA || !slotB)
	{
		return false;
	}

	int xA = (slotA->getType() == INV_SLOT) ? _selItem->getSlotX() : 0;
	int yA = (slotA->getType() == INV_SLOT) ? _selItem->getSlotY() : 0;
	int xB = (slotB->getType() == INV_SLOT) ? target->getSlotX() : 0;
	int yB = (slotB->getType() == INV_SLOT) ? target->getSlotY() : 0;

	const RuleItem *ruleA = _selItem->getRules();
	const RuleItem *ruleB = target->getRules();

	// 1. Check section restrictions
	if (!ruleA->canBePlacedIntoInventorySection(slotB) || !ruleB->canBePlacedIntoInventorySection(slotA))
	{
		_warning->showMessage(_game->getLanguage()->getString("STR_CANNOT_PLACE_ITEM_INTO_THIS_SECTION"));
		return false;
	}

	// 2. Check two-handed / blockBothHands conflicts when swapping into hands
	auto checkHandBlock = [&](const RuleInventory *destSlot, const RuleItem *movingRule, BattleItem *ignoredItem) -> bool
	{
		if (destSlot->getType() != INV_HAND) return true;
		BattleItem *otherHand = destSlot->isRightHand() ? _selUnit->getLeftHandWeapon() : _selUnit->getRightHandWeapon();
		if (otherHand && otherHand != ignoredItem && otherHand != _selItem)
		{
			if (movingRule->isBlockingBothHands() || otherHand->getRules()->isBlockingBothHands())
			{
				return false;
			}
		}
		return true;
	};
	if (!checkHandBlock(slotB, ruleA, target) || !checkHandBlock(slotA, ruleB, _selItem))
	{
		_warning->showMessage(_game->getLanguage()->getString("STR_CANNOT_PLACE_ITEM_INTO_THIS_SECTION"));
		return false;
	}

	// 3. Check grid fit
	if (!slotB->fitItemInSlot(ruleA, xB, yB) || !slotA->fitItemInSlot(ruleB, xA, yA))
	{
		_warning->showMessage(_game->getLanguage()->getString("STR_NOT_ENOUGH_SPACE"));
		return false;
	}

	// 4. Check overlaps ignoring both swapped items
	auto hasOtherOverlap = [&](BattleItem *movingItem, const RuleInventory *destSlot, int dx, int dy) -> bool
	{
		if (destSlot->getType() == INV_GROUND) return false;
		if (destSlot->getType() == INV_HAND)
		{
			for (const auto *bi : *_selUnit->getInventory())
			{
				if (bi != _selItem && bi != target && bi->getSlot() == destSlot)
					return true;
			}
			return false;
		}
		for (const auto *bi : *_selUnit->getInventory())
		{
			if (bi != _selItem && bi != target && bi->getSlot() == destSlot && bi->occupiesSlot(dx, dy, movingItem))
				return true;
		}
		return false;
	};

	if (hasOtherOverlap(_selItem, slotB, xB, yB) || hasOtherOverlap(target, slotA, xA, yA))
	{
		_warning->showMessage(_game->getLanguage()->getString("STR_NOT_ENOUGH_SPACE"));
		return false;
	}

	// 5. Check and spend TU cost for both moves
	int tuCost = _selItem->getMoveToCost(slotB) + target->getMoveToCost(slotA);
	if (_tu && !_selUnit->spendTimeUnits(tuCost))
	{
		_warning->showMessage(_game->getLanguage()->getString("STR_NOT_ENOUGH_TIME_UNITS"));
		return false;
	}

	// 6. Perform swap
	bool involvesGround = (slotA->getType() == INV_GROUND || slotB->getType() == INV_GROUND);
	if (slotB->getType() == INV_GROUND)
	{
		_stackLevel[target->getSlotX()][target->getSlotY()] -= 1;
	}

	moveItem(_selItem, slotB, xB, yB);
	moveItem(target, slotA, xA, yA);

	if (slotB->getType() == INV_GROUND)
	{
		_stackLevel[xB][yB] += 1;
	}
	if (slotA->getType() == INV_GROUND)
	{
		_stackLevel[xA][yA] += 1;
	}

	setSelectedItem(0);
	_game->getMod()->getSoundByDepth(_depth, Mod::ITEM_DROP)->play();
	if (involvesGround)
	{
		arrangeGround();
	}
	return true;
}
"""

s = open("src/Battlescape/Inventory.cpp", encoding="utf-8").read()
i = s.rfind("}")
open("src/Battlescape/Inventory.cpp", "w", encoding="utf-8").write(s[:i] + swap_code + "\n}")
print("Swap patch (cursor-tip) applied!")
