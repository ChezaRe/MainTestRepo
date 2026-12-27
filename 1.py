filepath = "src/Battlescape/Map.cpp"
with open(filepath, "r", encoding="utf-8") as f:
    content = f.read()

old_palette = (
    "\tSurface::setPalette(colors, firstcolor, ncolors);\n"
    "\tif (colors && ncolors > 1) {\n"
    "\t\tint bestIdx = _moveIndicatorColor, bestDist = 1000000000;\n"
    "\t\tfor (int i = 1; i < ncolors; ++i) {\n"
    "\t\t\tint idx = firstcolor + i;\n"
    "\t\t\tif (idx == 0 || idx >= 240) continue;\n"
    "\t\t\tint dr = (int)colors[i].r - 255, dg = (int)colors[i].g - 215, db = (int)colors[i].b;\n"
    "\t\t\tint dist = dr * dr + dg * dg + db * db;\n"
    "\t\t\tif (dist < bestDist) { bestDist = dist; bestIdx = idx; }\n"
    "\t\t}\n"
    "\t\t_moveIndicatorColor = (Uint8)bestIdx;\n"
    "\t}\n"
)

if old_palette not in content:
    raise RuntimeError("Palette block not found in src/Battlescape/Map.cpp")

content = content.replace(old_palette, "\tSurface::setPalette(colors, firstcolor, ncolors);\n", 1)

old_draw = "_txtAccuracy->setColor(_moveIndicatorColor);"
if old_draw not in content:
    raise RuntimeError("Draw color line not found in src/Battlescape/Map.cpp")

content = content.replace(old_draw, "_txtAccuracy->setColor(TXT_YELLOW);", 1)

with open(filepath, "w", encoding="utf-8") as f:
    f.write(content)
print("Fixed sprint/strafe arrow border in src/Battlescape/Map.cpp")
