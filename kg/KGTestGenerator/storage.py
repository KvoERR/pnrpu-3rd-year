import json
import os

DATA_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "data")
DATA_FILE = os.path.join(DATA_DIR, "tests.json")


def _empty_test(title: str = "Новый тест") -> dict:
    return {
        "id": None,
        "title": title,
        "subject": "",
        "class_name": "",
        "a4": True,
        "variants": [
            {"label": "Вариант 1", "questions": []},
        ],
    }


def load_tests() -> list[dict]:
    if not os.path.exists(DATA_FILE):
        return []
    try:
        with open(DATA_FILE, "r", encoding="utf-8") as f:
            data = json.load(f)
        if isinstance(data, list):
            return data
    except (json.JSONDecodeError, OSError):
        pass
    return []


def save_tests(tests: list[dict]) -> None:
    os.makedirs(DATA_DIR, exist_ok=True)
    with open(DATA_FILE, "w", encoding="utf-8") as f:
        json.dump(tests, f, ensure_ascii=False, indent=2)


def new_test() -> dict:
    test = _empty_test()
    test["id"] = _new_id(load_tests())
    return test


def _new_id(tests: list[dict]) -> int:
    return max([t.get("id") or 0 for t in tests], default=0) + 1


def add_variant(test: dict) -> None:
    n = len(test.get("variants", [])) + 1
    test.setdefault("variants", []).append({"label": f"Вариант {n}", "questions": []})