path = "src/Geoscape/AllocatePsiTrainingState.cpp"
with open(path, "r", encoding="utf-8") as f:
    text = f.read()

# Меняем ошибочную подстановку только в btnAssignAllSoldiersClick (где есть s->setPsiTraining(true))
text = text.replace(
    "applyPsiTrainingRowColors(_lstSoldiers, _game, soldier, row);\n\t\t\t_labSpace--;\n\t\t\ts->setPsiTraining(true);",
    "applyPsiTrainingRowColors(_lstSoldiers, _game, s, row);\n\t\t\t_labSpace--;\n\t\t\ts->setPsiTraining(true);"
)

with open(path, "w", encoding="utf-8") as f:
    f.write(text)
