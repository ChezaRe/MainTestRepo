import os, sys

def patch(path, rules):
    if not os.path.exists(path):
        sys.exit(f"[ERR] Нет файла: {path}")
    raw = open(path, "r", encoding="utf-8-sig").read()
    crlf = "\r\n" in raw
    txt = raw.replace("\r\n", "\n")
    for name, old, new in rules:
        if new in txt:
            print(f"[SKIP] {name}")
            continue
        if old not in txt:
            sys.exit(f"[ERR] Не найден блок: {name} в {path}")
        txt = txt.replace(old, new, 1)
        print(f"[OK] {name}")
    open(path, "w", encoding="utf-8").write(txt.replace("\n", "\r\n") if crlf else txt)

patch("src/Battlescape/TileEngine.h", [
    ("unordered_map include",
     "#include <set>",
     "#include <set>\n#include <unordered_map>"),
    ("flat visibilityCache",
     "\tstd::map<std::pair<int, int>, bool> _visibilityCache;",
     "\tstd::unordered_map<uint64_t, bool> _visibilityCache;")
])

patch("src/Battlescape/TileEngine.cpp", [
    ("fast visibilityCache methods",
     "void TileEngine::setVisibilityCache(Position from, Position to, bool visible)\n{\n\tstd::pair<int, int> key = std::make_pair(_save->getTileIndex(from), _save->getTileIndex(to));\n\t_visibilityCache.insert({key, visible});\n}\n\nbool TileEngine::getVisibilityCache(Position from, Position to)\n{\n\tstd::pair<int, int> key = std::make_pair(_save->getTileIndex(from), _save->getTileIndex(to));\n\treturn _visibilityCache[key];\n}\n\nbool TileEngine::hasEntry(Position from, Position to)\n{\n\tstd::pair<int, int> key = std::make_pair(_save->getTileIndex(from), _save->getTileIndex(to));\n\tif (_visibilityCache.find(key) != _visibilityCache.end())\n\t\treturn true;\n\treturn false;\n}",
     "void TileEngine::setVisibilityCache(Position from, Position to, bool visible)\n{\n\tuint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(_save->getTileIndex(from))) << 32) | static_cast<uint32_t>(_save->getTileIndex(to));\n\t_visibilityCache[key] = visible;\n}\n\nbool TileEngine::getVisibilityCache(Position from, Position to)\n{\n\tuint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(_save->getTileIndex(from))) << 32) | static_cast<uint32_t>(_save->getTileIndex(to));\n\tauto it = _visibilityCache.find(key);\n\treturn it != _visibilityCache.end() ? it->second : false;\n}\n\nbool TileEngine::hasEntry(Position from, Position to)\n{\n\tuint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(_save->getTileIndex(from))) << 32) | static_cast<uint32_t>(_save->getTileIndex(to));\n\treturn _visibilityCache.find(key) != _visibilityCache.end();\n}")
])

patch("src/Battlescape/AIModule.cpp", [
    ("avoid redundant forceRecalc on BA_WAIT",
     "\t// Step 1: Check whether we wait for someone else on our team to move first\n\tint myReachable = getReachableBy(_unit, _ranOutOfTUs, true).size();",
     "\t// Step 1: Check whether we wait for someone else on our team to move first\n\tint myReachable = getReachableBy(_unit, _ranOutOfTUs, _tuWhenChecking != _unit->getTimeUnits()).size();"),

    ("pre-filter active units before node loop",
     "\tstd::unordered_map<int, MoveEvaluation> moveMap;\n\tif (unitToWalkTo != NULL)",
     "\tstd::vector<BattleUnit*> activeUnits;\n\tactiveUnits.reserve(_save->getUnits()->size());\n\tfor (BattleUnit* u : *(_save->getUnits())) if (!u->isOut()) activeUnits.push_back(u);\n\tstd::unordered_map<int, MoveEvaluation> moveMap;\n\tif (unitToWalkTo != NULL)"),

    ("iterate activeUnits instead of all units in node loop",
     "\t\t\tfor (BattleUnit* unit : *(_save->getUnits()))\n\t\t\t{\n\t\t\t\tPosition unitPosition = unit->getPosition();\n\t\t\t\tif (unit->isOut())\n\t\t\t\t\tcontinue;",
     "\t\t\tfor (BattleUnit* unit : activeUnits)\n\t\t\t{\n\t\t\t\tPosition unitPosition = unit->getPosition();"),

    ("early tile-sight gate before heavy voxel raycasts",
     "\t\t\t\t\t\tif (!lineOfFire)\n\t\t\t\t\t\t{\n\t\t\t\t\t\t\toriginAction.target = unit->getPosition();",
     "\t\t\t\t\t\tif (!lineOfFire)\n\t\t\t\t\t\t{\n\t\t\t\t\t\t\tbool hasRoughSight = lineOfFireBeforeFriendCheck || hasTileSight(pos, unit->getPosition());\n\t\t\t\t\t\t\tif (!hasRoughSight && !(originAction.weapon && originAction.weapon->getArcingShot(BA_SNAPSHOT)) && !_grenade)\n\t\t\t\t\t\t\t\tcontinue;\n\t\t\t\t\t\t\toriginAction.target = unit->getPosition();"),

    ("avoid heap allocation in grenadeThrowAction check",
     "\t\t\t\t\t\t\tBattleAction* throwAction = grenadeThrowAction(originAction.target);\n\t\t\t\t\t\t\tif (throwAction)\n\t\t\t\t\t\t\t{\n\t\t\t\t\t\t\t\tif (!lineOfFire && !_save->getTile(originAction.target)->getDangerous())\n\t\t\t\t\t\t\t\t\tlineOfFire = validateArcingShot(throwAction, tile);\n\t\t\t\t\t\t\t\tdelete throwAction;\n\t\t\t\t\t\t\t}",
     "\t\t\t\t\t\t\tif (!lineOfFire && _grenade && !_save->getTile(originAction.target)->getDangerous())\n\t\t\t\t\t\t\t{\n\t\t\t\t\t\t\t\tBattleAction* throwAction = grenadeThrowAction(originAction.target);\n\t\t\t\t\t\t\t\tif (throwAction)\n\t\t\t\t\t\t\t\t{\n\t\t\t\t\t\t\t\t\tlineOfFire = validateArcingShot(throwAction, tile);\n\t\t\t\t\t\t\t\t\tdelete throwAction;\n\t\t\t\t\t\t\t\t}\n\t\t\t\t\t\t\t}")
])

print("\nГотово! Пересоберите проект в Release.")
