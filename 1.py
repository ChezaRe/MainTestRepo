import os

h_path = os.path.join("src", "Basescape", "SoldierAllStatCapsState.h")
with open(h_path, "r", encoding="utf-8") as f:
    code = f.read()

code = code.replace("\t\trefreshStats();\n\t\tdraw();\n", "\t\trefreshStats();\n")

with open(h_path, "w", encoding="utf-8") as f:
    f.write(code)
print(f"Updated {h_path}")
