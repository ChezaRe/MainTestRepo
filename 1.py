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

patch("src/Battlescape/AIModule.h", [
    ("AIModule.h grid",
     "\tstd::vector<PathfindingNode*> _allPathFindingNodes;",
     "\tstd::vector<PathfindingNode*> _allPathFindingNodes, _allNodesGrid;")
])

patch("src/Battlescape/AIModule.cpp", [
    ("brutalThink grid init",
     "\t_allPathFindingNodes = _save->getPathfinding()->findReachablePathFindingNodes(_unit, BattleActionCost(), dummy, true, NULL, NULL, false, false, bam);",
     "\t_allPathFindingNodes = _save->getPathfinding()->findReachablePathFindingNodes(_unit, BattleActionCost(), dummy, true, NULL, NULL, false, false, bam);\n"
     "\t_allNodesGrid.assign(_save->getMapSizeXYZ(), nullptr);\n"
     "\tfor (auto* pn : _allPathFindingNodes) { int i = _save->getTileIndex(pn->getPosition()); if (i >= 0 && i < (int)_allNodesGrid.size()) _allNodesGrid[i] = pn; }"),

    ("tuCostToReachPosition O(1)",
     "\tfor (auto pn : nodeVector)\n\t{\n\t\tif (pos == pn->getPosition())\n\t\t\treturn pn->getTUCost(false).time;",
     "\tif (!nodeVector.empty() && nodeVector.data() == _allPathFindingNodes.data()) {\n"
     "\t\tint i = _save->getTileIndex(pos);\n"
     "\t\tif (i >= 0 && i < (int)_allNodesGrid.size() && _allNodesGrid[i]) return _allNodesGrid[i]->getTUCost(false).time;\n"
     "\t}\n"
     "\tfor (auto pn : nodeVector)\n\t{\n\t\tif (pos == pn->getPosition())\n\t\t\treturn pn->getTUCost(false).time;"),

    ("isPathToPositionSave O(1)",
     "\tPathfindingNode *targetNode = NULL;\n\tfor (auto pn : _allPathFindingNodes)\n\t{\n\t\tif (target == pn->getPosition())\n\t\t{\n\t\t\ttargetNode = pn;\n\t\t\tbreak;\n\t\t}\n\t}",
     "\tint tIdx = _save->getTileIndex(target);\n"
     "\tPathfindingNode *targetNode = (tIdx >= 0 && tIdx < (int)_allNodesGrid.size()) ? _allNodesGrid[tIdx] : nullptr;"),

    ("closestPositionEnemyCouldReach O(1)",
     "\tfor (auto pn : _allPathFindingNodes)\n\t{\n\t\tPosition enemyPositon = _save->getTileCoords(enemy->getTileLastSpotted(_unit->getFaction()));\n\t\tif (_unit->isCheatOnMovement())\n\t\t\tenemyPositon = enemy->getPosition();\n\t\tif (enemyPositon == pn->getPosition())\n\t\t{\n\t\t\ttargetNode = pn;\n\t\t\ttu = pn->getTUCost(false).time;\n\t\t\tbreak;\n\t\t}\n\t}",
     "\tPosition enemyPositon = _unit->isCheatOnMovement() ? enemy->getPosition() : _save->getTileCoords(enemy->getTileLastSpotted(_unit->getFaction()));\n"
     "\tint eIdx = _save->getTileIndex(enemyPositon);\n"
     "\tif (eIdx >= 0 && eIdx < (int)_allNodesGrid.size() && _allNodesGrid[eIdx]) { targetNode = _allNodesGrid[eIdx]; tu = targetNode->getTUCost(false).time; }"),

    ("getPositionsOnPathTo O(1)",
     "\tPathfindingNode* targetNode = NULL;\n\tfor (auto pn : nodeVector)\n\t{\n\t\tif (target == pn->getPosition())\n\t\t{\n\t\t\ttargetNode = pn;\n\t\t\tbreak;\n\t\t}\n\t}",
     "\tPathfindingNode* targetNode = NULL;\n"
     "\tif (!nodeVector.empty() && nodeVector.data() == _allPathFindingNodes.data()) {\n"
     "\t\tint i = _save->getTileIndex(target); if (i >= 0 && i < (int)_allNodesGrid.size()) targetNode = _allNodesGrid[i];\n"
     "\t} else { for (auto pn : nodeVector) if (target == pn->getPosition()) { targetNode = pn; break; } }"),

    ("brutalGrenadeAction radius",
     "\t\tfor (int x = 0; x < _save->getMapSizeX(); ++x)\n\t\t{\n\t\t\tfor (int y = 0; y < _save->getMapSizeY(); ++y)\n\t\t\t{",
     "\t\tint minX = std::max(0, target->getPosition().x - radius), maxX = std::min(_save->getMapSizeX() - 1, target->getPosition().x + radius);\n"
     "\t\tint minY = std::max(0, target->getPosition().y - radius), maxY = std::min(_save->getMapSizeY() - 1, target->getPosition().y + radius);\n"
     "\t\tfor (int x = minX; x <= maxX; ++x)\n\t\t{\n\t\t\tfor (int y = minY; y <= maxY; ++y)\n\t\t\t{")
])

patch("src/Battlescape/TileEngine.h", [
    ("TileEngine.h buffer",
     "\tstd::map<std::pair<int, int>, bool> _visibilityCache;",
     "\tstd::map<std::pair<int, int>, bool> _visibilityCache;\n\tmutable std::vector<Position> _trajectoryBuffer;")
])

patch("src/Battlescape/TileEngine.cpp", [
    ("TileEngine reserve",
     "\t_staticLightCache.resize(save->getMapSizeXYZ(), 0);",
     "\t_staticLightCache.resize(save->getMapSizeXYZ(), 0);\n\t_trajectoryBuffer.reserve(256);"),
    ("isTileInLOS buffer",
     "\tPosition originVoxel = getOriginVoxel(tempAction, currentUnit->getTile());\n\tPosition scanVoxel;\n\tstd::vector<Position> _trajectory;",
     "\tPosition originVoxel = getOriginVoxel(tempAction, currentUnit->getTile());\n\tPosition scanVoxel;\n\t_trajectoryBuffer.clear(); auto& _trajectory = _trajectoryBuffer;"),
    ("checkVoxelExposure buffer",
     "\tstd::vector<Position> _trajectory;\n\tPosition scanVoxel;\n\tBattleUnit *targetUnit = tile->getUnit();",
     "\t_trajectoryBuffer.clear(); auto& _trajectory = _trajectoryBuffer;\n\tPosition scanVoxel;\n\tBattleUnit *targetUnit = tile->getUnit();"),
    ("canTargetUnit buffer",
     "bool TileEngine::canTargetUnit(Position *originVoxel, Tile *tile, Position *scanVoxel, BattleUnit *excludeUnit, bool rememberObstacles, BattleUnit *potentialUnit)\n{\n\tstd::vector<Position> _trajectory;",
     "bool TileEngine::canTargetUnit(Position *originVoxel, Tile *tile, Position *scanVoxel, BattleUnit *excludeUnit, bool rememberObstacles, BattleUnit *potentialUnit)\n{\n\t_trajectoryBuffer.clear(); auto& _trajectory = _trajectoryBuffer;"),
    ("canTargetTile buffer",
     "\tPosition targetVoxel = Position((tile->getPosition().x * 16), (tile->getPosition().y * 16), tile->getPosition().z * 24);\n\tstd::vector<Position> _trajectory;",
     "\tPosition targetVoxel = Position((tile->getPosition().x * 16), (tile->getPosition().y * 16), tile->getPosition().z * 24);\n\t_trajectoryBuffer.clear(); auto& _trajectory = _trajectoryBuffer;")
])

patch("src/Battlescape/Map.h", [
    ("Map.h cache",
     "\tint _cacheAccuracyTextColor = -1;",
     "\tint _cacheAccuracyTextColor = -1, _cacheMaxVoxels = 0;\n\tdouble _cacheMaxExposure = 0.0;\n\tmutable std::vector<std::pair<Position, int>> _nvPlayerUnitsCache;")
])

patch("src/Battlescape/Map.cpp", [
    ("drawTerrain NV cache",
     "\tsurface->lock();\n\tconst Position cameraPos = _camera->getMapOffset();",
     "\t_nvPlayerUnitsCache.clear();\n"
     "\tif (_nvColor != 0) for (const auto* bu : *_save->getUnits()) if (bu->getFaction() == FACTION_PLAYER && !bu->isOut()) _nvPlayerUnitsCache.emplace_back(bu->getPosition(), bu->getMaxViewDistanceAtDarkSquared());\n"
     "\tsurface->lock();\n\tconst Position cameraPos = _camera->getMapOffset();"),
    ("drawTerrain restore voxels",
     "\t\t\t\t\t\t\t\t\t\t_txtAccuracy->setColor(_cacheAccuracyTextColor);\n\t\t\t\t\t\t\t\t\t\ttargetSelf = _cacheTargetSelf;",
     "\t\t\t\t\t\t\t\t\t\t_txtAccuracy->setColor(_cacheAccuracyTextColor);\n\t\t\t\t\t\t\t\t\t\ttargetSelf = _cacheTargetSelf;\n\t\t\t\t\t\t\t\t\t\tmaxVoxels = _cacheMaxVoxels; maxExposure = _cacheMaxExposure;"),
    ("drawTerrain save voxels",
     "\t\t\t\t\t\t\t\t\t\t_cacheIsKneeled = isKneeled;\n\t\t\t\t\t\t\t\t\t\t_cacheTargetSelf = targetSelf;",
     "\t\t\t\t\t\t\t\t\t\t_cacheIsKneeled = isKneeled;\n\t\t\t\t\t\t\t\t\t\t_cacheTargetSelf = targetSelf;\n\t\t\t\t\t\t\t\t\t\t_cacheMaxVoxels = maxVoxels; _cacheMaxExposure = maxExposure;"),
    ("reShade NV cache",
     "\t// hybrid night vision (local)\n\tfor (const auto* bu : *_save->getUnits())\n\t{\n\t\tif (bu->getFaction() == FACTION_PLAYER && !bu->isOut())\n\t\t{\n\t\t\tif (Position::distance2dSq(tile->getPosition(), bu->getPosition()) <= bu->getMaxViewDistanceAtDarkSquared())\n\t\t\t{\n\t\t\t\treturn tile->getShade() > _fadeShade ? _fadeShade : tile->getShade();\n\t\t\t}\n\t\t}\n\t}",
     "\tfor (const auto& e : _nvPlayerUnitsCache)\n\t\tif (Position::distance2dSq(tile->getPosition(), e.first) <= e.second)\n\t\t\treturn tile->getShade() > _fadeShade ? _fadeShade : tile->getShade();")
])

print("\nГотово! Пересоберите проект в Release.")
