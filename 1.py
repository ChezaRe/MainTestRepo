from pathlib import Path

def main():
    r = next(d for d in [Path(__file__).resolve().parent, Path.cwd(), Path.cwd().parent] if (d / "src/Basescape/SellState.cpp").is_file())

    for rel, marker in [
        ("src/Basescape/SellState.cpp", "namespace { std::string s_sCat, s_sSrch; TransferSortDirection s_sSort = TransferSortDirection::BY_LIST_ORDER; bool s_sRest = false; }"),
        ("src/Basescape/PurchaseState.cpp", "namespace { std::string s_pCat, s_pSrch; bool s_pRest = false; }")
    ]:
        p = r / rel
        txt = p.read_text("utf-8")
        nl = "\r\n" if "\r\n" in txt else "\n"
        while txt.count(marker) > 1:
            idx = txt.rfind(marker)
            end = idx + len(marker)
            if txt[end:end+len(nl)] == nl:
                end += len(nl)
            txt = txt[:idx] + txt[end:]
        p.write_text(txt, "utf-8")
        print(f"[OK] {p.name}: дубликат namespace удалён (осталось: {txt.count(marker)})")

if __name__ == "__main__":
    main()

