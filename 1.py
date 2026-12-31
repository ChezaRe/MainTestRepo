import os
import sys

def replace_block(filepath, old_block, new_block):
    if not os.path.exists(filepath):
        print(f"[ERROR] Файл не найден: {filepath}")
        return False

    with open(filepath, "rb") as f:
        raw = f.read()

    has_crlf = b"\r\n" in raw
    content = raw.decode("utf-8").replace("\r\n", "\n")

    if new_block in content:
        print(f"[SKIP] Изменения уже применены: {filepath}")
        return True

    if old_block not in content:
        print(f"[ERROR] Не найден целевой блок в файле: {filepath}")
        return False

    content = content.replace(old_block, new_block, 1)

    if has_crlf:
        content = content.replace("\n", "\r\n")

    with open(filepath, "wb") as f:
        f.write(content.encode("utf-8"))

    print(f"[OK] Успешно обновлен: {filepath}")
    return True


def main():
    ok = True

    # 1. src/Basescape/PurchaseState.cpp
    purchase_old = """\telse if (_game->isMiddleClick(action, true))
\t{
\t\tif (getRow().type == TRANSFER_SOLDIER)
\t\t{
\t\t\tRuleSoldier *rule = (RuleSoldier*)getRow().rule;
\t\t\tif (rule != 0)
\t\t\t{
\t\t\t\tif (_game->isCtrlPressed(true))
\t\t\t\t{
\t\t\t\t\t_game->pushState(new TransformationTreeViewerState(rule));
\t\t\t\t}
\t\t\t\telse
\t\t\t\t{
\t\t\t\t\tstd::string articleId = rule->getType();
\t\t\t\t\tUfopaedia::openArticle(_game, articleId);
\t\t\t\t}
\t\t\t}
\t\t}
\t\telse if (getRow().type == TRANSFER_ITEM)
\t\t{
\t\t\tRuleItem *rule = (RuleItem*)getRow().rule;
\t\t\tif (rule != 0)
\t\t\t{
\t\t\t\tif (_game->isCtrlPressed(true))
\t\t\t\t{
\t\t\t\t\tauto *ttv = new TechTreeViewerState();
\t\t\t\t\tttv->setSelectedTopic(rule->getType(), TTV_ITEMS, true);
\t\t\t\t\t_game->pushState(ttv);
\t\t\t\t}
\t\t\t\telse
\t\t\t\t{
\t\t\t\t\tstd::string articleId = rule->getUfopediaType();
\t\t\t\t\tUfopaedia::openArticle(_game, articleId);
\t\t\t\t}
\t\t\t}
\t\t}
\t\telse if (getRow().type == TRANSFER_CRAFT)
\t\t{
\t\t\tRuleCraft *rule = (RuleCraft*)getRow().rule;
\t\t\tif (rule != 0)
\t\t\t{
\t\t\t\tif (_game->isCtrlPressed(true))
\t\t\t\t{
\t\t\t\t\tauto *ttv = new TechTreeViewerState();
\t\t\t\t\tttv->setSelectedTopic(rule->getType(), TTV_CRAFTS, true);
\t\t\t\t\t_game->pushState(ttv);
\t\t\t\t}
\t\t\t\telse
\t\t\t\t{
\t\t\t\t\tstd::string articleId = rule->getType();
\t\t\t\t\tUfopaedia::openArticle(_game, articleId);
\t\t\t\t}
\t\t\t}
\t\t}
\t}"""

    purchase_new = """\telse if (_game->isMiddleClick(action, true))
\t{
\t\tif (getRow().type == TRANSFER_SOLDIER)
\t\t{
\t\t\tRuleSoldier *rule = (RuleSoldier*)getRow().rule;
\t\t\tif (rule != 0)
\t\t\t{
\t\t\t\tif (_game->isCtrlPressed(true))
\t\t\t\t{
\t\t\t\t\tstd::string articleId = rule->getType();
\t\t\t\t\tUfopaedia::openArticle(_game, articleId);
\t\t\t\t}
\t\t\t\telse
\t\t\t\t{
\t\t\t\t\t_game->pushState(new TransformationTreeViewerState(rule));
\t\t\t\t}
\t\t\t}
\t\t}
\t\telse if (getRow().type == TRANSFER_ITEM)
\t\t{
\t\t\tRuleItem *rule = (RuleItem*)getRow().rule;
\t\t\tif (rule != 0)
\t\t\t{
\t\t\t\tif (_game->isCtrlPressed(true))
\t\t\t\t{
\t\t\t\t\tstd::string articleId = rule->getUfopediaType();
\t\t\t\t\tUfopaedia::openArticle(_game, articleId);
\t\t\t\t}
\t\t\t\telse
\t\t\t\t{
\t\t\t\t\tauto *ttv = new TechTreeViewerState();
\t\t\t\t\tttv->setSelectedTopic(rule->getType(), TTV_ITEMS, true);
\t\t\t\t\t_game->pushState(ttv);
\t\t\t\t}
\t\t\t}
\t\t}
\t\telse if (getRow().type == TRANSFER_CRAFT)
\t\t{
\t\t\tRuleCraft *rule = (RuleCraft*)getRow().rule;
\t\t\tif (rule != 0)
\t\t\t{
\t\t\t\tif (_game->isCtrlPressed(true))
\t\t\t\t{
\t\t\t\t\tstd::string articleId = rule->getType();
\t\t\t\t\tUfopaedia::openArticle(_game, articleId);
\t\t\t\t}
\t\t\t\telse
\t\t\t\t{
\t\t\t\t\tauto *ttv = new TechTreeViewerState();
\t\t\t\t\tttv->setSelectedTopic(rule->getType(), TTV_CRAFTS, true);
\t\t\t\t\t_game->pushState(ttv);
\t\t\t\t}
\t\t\t}
\t\t}
\t}"""

    ok &= replace_block("src/Basescape/PurchaseState.cpp", purchase_old, purchase_new)

    # 2. src/Basescape/SellState.cpp
    sell_old = """\telse if (_game->isMiddleClick(action, true))
\t{
\t\tif (getRow().type == TRANSFER_ITEM)
\t\t{
\t\t\tRuleItem *rule = (RuleItem*)getRow().rule;
\t\t\tif (rule != 0)
\t\t\t{
\t\t\t\tstd::string articleId = rule->getUfopediaType();
\t\t\t\tconst RuleResearch *selectedTopic = _game->getMod()->getResearch(articleId, false);
\t\t\t\tif (selectedTopic)
\t\t\t\t{
\t\t\t\t\tif (_game->isCtrlPressed())
\t\t\t\t\t{
\t\t\t\t\t\tUfopaedia::openArticle(_game, articleId);
\t\t\t\t\t}
\t\t\t\t\telse
\t\t\t\t\t{
\t\t\t\t\t\t_game->pushState(new TechTreeViewerState(selectedTopic, 0));
\t\t\t\t\t}
\t\t\t\t}
\t\t\t}
\t\t}
\t\telse if (getRow().type == TRANSFER_CRAFT)
\t\t{
\t\t\tCraft *rule = (Craft*)getRow().rule;
\t\t\tif (rule != 0)
\t\t\t{
\t\t\t\tstd::string articleId = rule->getRules()->getType();
\t\t\t\tif (_game->isCtrlPressed(true))
\t\t\t\t{
\t\t\t\t\tUfopaedia::openArticle(_game, articleId);
\t\t\t\t}
\t\t\t\telse
\t\t\t\t{
\t\t\t\t\t_game->pushState(new TechTreeViewerState(0, 0, 0, rule->getRules()));
\t\t\t\t}
\t\t\t}
\t\t}
\t}"""

    sell_new = """\telse if (_game->isMiddleClick(action, true))
\t{
\t\tif (getRow().type == TRANSFER_ITEM)
\t\t{
\t\t\tRuleItem *rule = (RuleItem*)getRow().rule;
\t\t\tif (rule != 0)
\t\t\t{
\t\t\t\tstd::string articleId = rule->getUfopediaType();
\t\t\t\tif (_game->isCtrlPressed(true))
\t\t\t\t{
\t\t\t\t\tUfopaedia::openArticle(_game, articleId);
\t\t\t\t}
\t\t\t\telse
\t\t\t\t{
\t\t\t\t\tconst RuleResearch *selectedTopic = _game->getMod()->getResearch(articleId, false);
\t\t\t\t\tif (selectedTopic)
\t\t\t\t\t{
\t\t\t\t\t\t_game->pushState(new TechTreeViewerState(selectedTopic, 0));
\t\t\t\t\t}
\t\t\t\t\telse
\t\t\t\t\t{
\t\t\t\t\t\tauto *ttv = new TechTreeViewerState();
\t\t\t\t\t\tttv->setSelectedTopic(rule->getType(), TTV_ITEMS, true);
\t\t\t\t\t\t_game->pushState(ttv);
\t\t\t\t\t}
\t\t\t\t}
\t\t\t}
\t\t}
\t\telse if (getRow().type == TRANSFER_CRAFT)
\t\t{
\t\t\tCraft *rule = (Craft*)getRow().rule;
\t\t\tif (rule != 0)
\t\t\t{
\t\t\t\tstd::string articleId = rule->getRules()->getType();
\t\t\t\tif (_game->isCtrlPressed(true))
\t\t\t\t{
\t\t\t\t\tUfopaedia::openArticle(_game, articleId);
\t\t\t\t}
\t\t\t\telse
\t\t\t\t{
\t\t\t\t\t_game->pushState(new TechTreeViewerState(0, 0, 0, rule->getRules()));
\t\t\t\t}
\t\t\t}
\t\t}
\t}"""

    ok &= replace_block("src/Basescape/SellState.cpp", sell_old, sell_new)

    # 3. src/Ufopaedia/Ufopaedia.cpp
    ufopaedia_old = """\tvoid Ufopaedia::openArticle(Game *game, const std::string &article_id)
\t{
\t\tauto state = createCommonArticleState(game->getSavedGame(), game->getMod());
\t\tstate->current_index = getArticleIndex(state->articleList, article_id);
\t\tif (state->current_index != ArticleCommonState::invalid)
\t\t{
\t\t\tgame->pushState(createArticleState(std::move(state)));
\t\t}
\t}"""

    ufopaedia_new = """\tvoid Ufopaedia::openArticle(Game *game, const std::string &article_id)
\t{
\t\tauto state = createCommonArticleState(game->getSavedGame(), game->getMod());
\t\tstate->current_index = getArticleIndex(state->articleList, article_id);
\t\tif (state->current_index == ArticleCommonState::invalid)
\t\t{
\t\t\tArticleDefinition *article = game->getMod()->getUfopaediaArticle(article_id, false);
\t\t\tif (article && article->section != UFOPAEDIA_NOT_AVAILABLE)
\t\t\t{
\t\t\t\tstate->articleList.push_back(article);
\t\t\t\tstate->articleStatusList.push_back(game->getSavedGame()->getUfopediaRuleStatus(article->id) == ArticleDefinition::PEDIA_STATUS_HIDDEN);
\t\t\t\tstate->current_index = state->articleList.size() - 1;
\t\t\t}
\t\t}
\t\tif (state->current_index != ArticleCommonState::invalid)
\t\t{
\t\t\tgame->pushState(createArticleState(std::move(state)));
\t\t}
\t}"""

    ok &= replace_block("src/Ufopaedia/Ufopaedia.cpp", ufopaedia_old, ufopaedia_new)

    if not ok:
        sys.exit(1)
    print("\nВсе патчи успешно применены!")


if __name__ == "__main__":
    main()
