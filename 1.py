filepath = "src/Battlescape/Map.cpp"
with open(filepath, "r", encoding="utf-8") as f:
    content = f.read()

old = "invItem->getRules()->getFloorSprite() != nullptr"
new = "invItem->getRules()->getFloorSprite() >= 0"

if old not in content:
    raise RuntimeError(f"Pattern not found in {filepath}")

content = content.replace(old, new, 1)
with open(filepath, "w", encoding="utf-8") as f:
    f.write(content)
print("Fixed getFloorSprite() check in src/Battlescape/Map.cpp")
