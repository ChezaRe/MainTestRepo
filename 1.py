import os
from pathlib import Path

# Определяем папку, где лежит сам скрипт (важно при запуске двойным кликом)
base_dir = Path(__file__).resolve().parent

def clean_bak_files():
    # Рекурсивно ищем все файлы с расширением .bak (без учета регистра на Windows)
    bak_files = [f for f in base_dir.rglob("*") if f.is_file() and f.suffix.lower() == ".bak"]

    if not bak_files:
        print(f"Файлы .bak в папке '{base_dir}' и подпапках не найдены.")
        return

    print(f"Найдено файлов .bak: {len(bak_files)}\n")
    for f in bak_files:
        print(f" - {f.relative_to(base_dir)}")

    confirm = input("\nУдалить все перечисленные файлы? (y/n): ").strip().lower()
    if confirm in ("y", "д", "yes", "да"):
        deleted = 0
        for f in bak_files:
            try:
                f.unlink()
                deleted += 1
            except Exception as e:
                print(f"Ошибка при удалении {f}: {e}")
        print(f"\nГотово! Удалено файлов: {deleted}.")
    else:
        print("\nУдаление отменено.")

if __name__ == "__main__":
    try:
        clean_bak_files()
    except Exception as e:
        print(f"\nКритическая ошибка: {e}")
    finally:
        input("\nНажмите Enter для выхода...")
