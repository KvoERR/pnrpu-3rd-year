import base64
import json
import os
import random
import re
import uuid

import flet as ft
from PIL import Image

from test_renderer import render_test_png

RANDOM_RANGE = re.compile(r"\$r\(\s*(-?\d+)\s*;\s*(-?\d+)\s*\)")


def substitute_random(text: str) -> str:
    def repl(m):
        a, b = int(m.group(1)), int(m.group(2))
        lo, hi = min(a, b), max(a, b)
        return str(random.randint(lo, hi))

    return RANDOM_RANGE.sub(repl, text)

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
OUT_DIR = os.path.join(BASE_DIR, "output")
DATA_DIR = os.path.join(BASE_DIR, "data")
DATA_PATH = os.path.join(DATA_DIR, "tests.json")

INVALID_CHARS = re.compile(r'[\\/:*?"<>|\r\n\t]+')


def safe_name(text: str, fallback: str = "тест", limit: int = 60) -> str:
    cleaned = INVALID_CHARS.sub("_", (text or "").strip()).strip(" .")
    return cleaned[:limit] or fallback


def new_variant(questions: str = "") -> dict:
    return {"id": uuid.uuid4().hex, "questions": questions, "pictures": [], "image": None}


def new_test(title: str) -> dict:
    return {
        "id": uuid.uuid4().hex,
        "title": title,
        "variants": [new_variant()],
    }


def normalize_questions(value) -> str:
    if isinstance(value, list):
        return "\n".join(str(q) for q in value)
    if isinstance(value, str):
        s = value.strip()
        if s.startswith("[") and s.endswith("]"):
            try:
                parsed = json.loads(s)
                if isinstance(parsed, list):
                    return "\n".join(str(q) for q in parsed)
            except (ValueError, TypeError):
                pass
        return value
    return ""


def migrate_pictures(data: dict) -> dict:
    for test in data.get("tests", []):
        for variant in test.get("variants", []):
            pics = variant.get("pictures")
            if not isinstance(pics, list):
                pics = []
            legacy = variant.pop("picture", None)
            if legacy and legacy not in pics:
                pics.insert(0, legacy)
            variant["pictures"] = [p for p in pics if p]
            variant["questions"] = normalize_questions(variant.get("questions"))
    return data


def load_data() -> dict:
    if os.path.exists(DATA_PATH):
        try:
            with open(DATA_PATH, encoding="utf-8") as f:
                data = json.load(f)
            if isinstance(data.get("tests"), list):
                return migrate_pictures(data)
        except (OSError, json.JSONDecodeError):
            pass
    return {"tests": [new_test("Тест 1")]}


def image_data_uri(path: str) -> str | None:
    try:
        with open(path, "rb") as f:
            raw = f.read()
    except OSError:
        return None
    return "data:image/png;base64," + base64.b64encode(raw).decode("ascii")


def main(page: ft.Page):
    page.title = "Генератор тестов"
    page.theme_mode = ft.ThemeMode.LIGHT
    page.padding = 0
    page.bgcolor = ft.Colors.GREY_50
    page.window.width = 1240
    page.window.height = 860
    page.window.min_width = 900
    page.window.min_height = 600

    data = load_data()
    state = {"selected_id": data["tests"][0]["id"] if data["tests"] else None}

    picker = ft.FilePicker()
    page.services.append(picker)

    def save():
        os.makedirs(DATA_DIR, exist_ok=True)
        with open(DATA_PATH, "w", encoding="utf-8") as f:
            json.dump(data, f, ensure_ascii=False, indent=2)

    def get_test(test_id):
        return next((t for t in data["tests"] if t["id"] == test_id), None)

    def snack(message: str, color=ft.Colors.GREY_800):
        page.show_dialog(ft.SnackBar(ft.Text(message, color=ft.Colors.WHITE), bgcolor=color))

    def open_output(e=None):
        os.makedirs(OUT_DIR, exist_ok=True)
        os.startfile(OUT_DIR)

    tests_list = ft.ListView(expand=True, spacing=4, padding=ft.Padding.symmetric(vertical=4))

    def test_tile(test):
        selected = test["id"] == state["selected_id"]
        return ft.Container(
            key=f"tile-{test['id']}",
            bgcolor=ft.Colors.BLUE_50 if selected else None,
            border_radius=8,
            padding=ft.Padding.only(left=10, right=2, top=6, bottom=6),
            ink=True,
            on_click=lambda e, tid=test["id"]: select_test(tid),
            content=ft.Row(
                [
                    ft.Column(
                        [
                            ft.Text(
                                test["title"] or "Без названия",
                                size=14,
                                weight=ft.FontWeight.BOLD if selected else ft.FontWeight.NORMAL,
                                max_lines=1,
                                overflow=ft.TextOverflow.ELLIPSIS,
                            ),
                            ft.Text(
                                f"Вариантов: {len(test['variants'])}",
                                size=11,
                                color=ft.Colors.GREY_600,
                            ),
                        ],
                        spacing=2,
                        expand=True,
                    ),
                    ft.IconButton(
                        ft.Icons.DELETE_OUTLINE,
                        icon_size=18,
                        tooltip="Удалить тест",
                        on_click=lambda e, tid=test["id"]: ask_delete_test(tid),
                    ),
                ],
                vertical_alignment=ft.CrossAxisAlignment.CENTER,
            ),
        )

    def rebuild_sidebar():
        tests_list.controls = [test_tile(t) for t in data["tests"]]
        if not data["tests"]:
            tests_list.controls = [
                ft.Container(
                    ft.Text("Пока нет тестов", size=12, color=ft.Colors.GREY_500),
                    padding=ft.Padding.all(12),
                )
            ]

    def select_test(test_id):
        state["selected_id"] = test_id
        rebuild_sidebar()
        rebuild_content()
        page.update()

    def add_test(e=None):
        test = new_test(f"Тест {len(data['tests']) + 1}")
        data["tests"].append(test)
        state["selected_id"] = test["id"]
        save()
        rebuild_sidebar()
        rebuild_content()
        page.update()

    def ask_delete_test(test_id):
        test = get_test(test_id)
        if not test:
            return

        def do_delete(e):
            data["tests"] = [t for t in data["tests"] if t["id"] != test_id]
            if state["selected_id"] == test_id:
                state["selected_id"] = data["tests"][0]["id"] if data["tests"] else None
            save()
            rebuild_sidebar()
            rebuild_content()
            page.pop_dialog()
            page.update()

        page.show_dialog(
            ft.AlertDialog(
                modal=True,
                title=ft.Text("Удалить тест?"),
                content=ft.Text(
                    f"«{test['title'] or 'Без названия'}» и все его варианты будут удалены из списка. "
                    "Сохранённые картинки в папке output останутся на диске."
                ),
                actions=[
                    ft.TextButton("Отмена", on_click=lambda e: page.pop_dialog()),
                    ft.FilledButton("Удалить", on_click=do_delete),
                ],
            )
        )

    def add_variant(test):
        test["variants"].append(new_variant())
        save()
        rebuild_sidebar()
        rebuild_content()
        page.update()

    def delete_variant(test, variant):
        test["variants"] = [v for v in test["variants"] if v["id"] != variant["id"]]
        save()
        rebuild_sidebar()
        rebuild_content()
        page.update()

    def render_variant(test, variant, index) -> str | None:
        questions = [substitute_random(q.strip()) for q in normalize_questions(variant.get("questions")).splitlines() if q.strip()]
        if not questions:
            snack("Добавьте хотя бы один вопрос — иначе картинка получится пустой.", ft.Colors.RED_400)
            return None
        os.makedirs(OUT_DIR, exist_ok=True)
        filename = f"{safe_name(test['title'])}_вариант{index + 1}.png"
        path = os.path.join(OUT_DIR, filename)
        render_test_png(
            path,
            title=test["title"] or "Тест",
            questions=questions,
            pictures=variant.get("pictures") or [],
        )
        variant["image"] = path
        save()
        return path

    def preview_block(path):
        src = image_data_uri(path)
        if src is None:
            return ft.Text("Файл не найден — постройте картинку заново.", size=12, color=ft.Colors.RED)
        try:
            with Image.open(path) as im:
                img_w, img_h = im.size
        except OSError:
            img_w, img_h = 1, 1
        disp_w = 420
        disp_h = max(60, min(240, round(disp_w * img_h / max(img_w, 1))))
        return ft.Column(
            [
                ft.Container(
                    ft.Image(src=src, width=disp_w, height=disp_h, fit=ft.BoxFit.CONTAIN, border_radius=6),
                    border=ft.Border.all(1, ft.Colors.GREY_300),
                    border_radius=8,
                    padding=4,
                    bgcolor=ft.Colors.WHITE,
                ),
                ft.Row(
                    [
                        ft.Text(
                            os.path.basename(path),
                            size=11,
                            color=ft.Colors.GREY_600,
                            expand=True,
                        ),
                        ft.TextButton(
                            "Открыть папку",
                            icon=ft.Icons.FOLDER_OPEN,
                            on_click=open_output,
                        ),
                    ],
                    spacing=8,
                    vertical_alignment=ft.CrossAxisAlignment.CENTER,
                ),
            ],
            spacing=4,
            horizontal_alignment=ft.CrossAxisAlignment.START,
        )

    def pictures_block(variant):
        pics = variant.get("pictures") or []
        rows = []
        for i, path in enumerate(pics):
            src = image_data_uri(path) if path else None
            thumb = (
                ft.Image(src=src, width=96, height=64, fit=ft.BoxFit.CONTAIN, border_radius=4)
                if src
                else ft.Icon(ft.Icons.BROKEN_IMAGE, size=28, color=ft.Colors.GREY_400)
            )

            def remove_picture(e, idx=i, v=variant):
                if 0 <= idx < len(v.get("pictures") or []):
                    v["pictures"].pop(idx)
                save()
                rebuild_content()
                page.update()

            rows.append(
                ft.Row(
                    [
                        thumb,
                        ft.Column(
                            [
                                ft.Text(f"Рисунок {i + 1}", size=12, weight=ft.FontWeight.BOLD),
                                ft.Text(
                                    os.path.basename(path) if path else "Файл не найден",
                                    size=11,
                                    color=ft.Colors.GREY_600,
                                    max_lines=1,
                                    overflow=ft.TextOverflow.ELLIPSIS,
                                ),
                            ],
                            spacing=2,
                            expand=True,
                        ),
                        ft.IconButton(
                            ft.Icons.CLOSE,
                            icon_size=18,
                            tooltip="Убрать картинку",
                            on_click=remove_picture,
                        ),
                    ],
                    spacing=10,
                    vertical_alignment=ft.CrossAxisAlignment.CENTER,
                )
            )
        if not rows:
            return ft.Container(visible=False)
        return ft.Container(
            bgcolor=ft.Colors.GREY_50,
            border=ft.Border.all(1, ft.Colors.GREY_300),
            border_radius=8,
            padding=ft.Padding.all(8),
            content=ft.Column(rows, spacing=6),
        )

    def variant_card(test, variant, index):
        holder = ft.Column(spacing=4, visible=False)
        existing = variant.get("image")
        if existing and os.path.exists(existing):
            holder.controls = [preview_block(existing)]
            holder.visible = True

        def on_questions(e, v=variant):
            v["questions"] = e.control.value
            save()

        def make_image(e, t=test, v=variant, idx=index, box=holder):
            path = render_variant(t, v, idx)
            if not path:
                return
            box.controls = [preview_block(path)]
            box.visible = True
            page.update()
            snack(f"Готово: {os.path.basename(path)}", ft.Colors.GREEN_600)

        async def attach_picture(e, v=variant):
            files = await picker.pick_files(
                dialog_title="Выберите картинку",
                file_type=ft.FilePickerFileType.IMAGE,
                allow_multiple=True,
            )
            if not files:
                return
            added = 0
            for f in files:
                chosen = f.path
                if chosen and os.path.exists(chosen):
                    v.setdefault("pictures", []).append(chosen)
                    added += 1
            if not added:
                snack("Не удалось прочитать выбранный файл.", ft.Colors.RED_400)
                return
            save()
            rebuild_content()
            page.update()

        return ft.Container(
            key=f"variant-{variant['id']}",
            bgcolor=ft.Colors.WHITE,
            border=ft.Border.all(1, ft.Colors.GREY_300),
            border_radius=10,
            padding=ft.Padding.all(16),
            content=ft.Column(
                [
                    ft.Row(
                        [
                            ft.Text(f"Вариант {index + 1}", size=15, weight=ft.FontWeight.BOLD, expand=True),
                            ft.TextButton(
                                "Картинка",
                                icon=ft.Icons.ADD_PHOTO_ALTERNATE,
                                on_click=attach_picture,
                            ),
                            ft.FilledTonalButton(
                                "На печать",
                                icon=ft.Icons.IMAGE_OUTLINED,
                                on_click=make_image,
                            ),
                            ft.IconButton(
                                ft.Icons.DELETE_OUTLINE,
                                icon_size=18,
                                tooltip="Удалить вариант",
                                on_click=lambda e, t=test, v=variant: delete_variant(t, v),
                            ),
                        ],
                        vertical_alignment=ft.CrossAxisAlignment.CENTER,
                        spacing=8,
                    ),
                    pictures_block(variant),
                    ft.Row(
                        [
                            ft.TextField(
                                value=variant.get("questions") or "",
                                multiline=True,
                                min_lines=5,
                                max_lines=14,
                                hint_text="Каждый вопрос — с новой строки",
                                on_change=on_questions,
                                expand=True,
                            )
                        ]
                    ),
                    holder,
                ],
                spacing=10,
            ),
        )

    def test_header(test):
        def on_title(e, t=test):
            t["title"] = e.control.value
            save()
            rebuild_sidebar()
            page.update()

        return ft.Row(
            [
                ft.TextField(
                    label="Название теста",
                    value=test["title"],
                    text_size=18,
                    on_change=on_title,
                    expand=True,
                )
            ]
        )

    content = ft.Column(expand=True, scroll=ft.ScrollMode.AUTO, spacing=16)

    def rebuild_content():
        content.controls.clear()
        test = get_test(state["selected_id"])
        if not test:
            content.controls.append(
                ft.Container(
                    ft.Column(
                        [
                            ft.Icon(ft.Icons.QUIZ_OUTLINED, size=48, color=ft.Colors.GREY_400),
                            ft.Text("Выберите тест слева", size=16, color=ft.Colors.GREY_600),
                            ft.Text(
                                "или создайте новый кнопкой «+»",
                                size=13,
                                color=ft.Colors.GREY_500,
                            ),
                        ],
                        horizontal_alignment=ft.CrossAxisAlignment.CENTER,
                        spacing=8,
                    ),
                    alignment=ft.Alignment.CENTER,
                    expand=True,
                    padding=ft.Padding.only(top=120),
                )
            )
            return

        content.controls.append(test_header(test))
        content.controls.append(
            ft.Row(
                [
                    ft.Text("Варианты", size=18, weight=ft.FontWeight.BOLD, expand=True),
                    ft.FilledButton(
                        "Добавить вариант",
                        icon=ft.Icons.ADD,
                        on_click=lambda e, t=test: add_variant(t),
                    ),
                ],
                vertical_alignment=ft.CrossAxisAlignment.CENTER,
            )
        )
        for index, variant in enumerate(test["variants"]):
            content.controls.append(variant_card(test, variant, index))
        if not test["variants"]:
            content.controls.append(
                ft.Text("В этом тесте нет вариантов — добавьте первый.", size=13, color=ft.Colors.GREY_600)
            )

    sidebar = ft.Container(
        width=300,
        bgcolor=ft.Colors.WHITE,
        padding=ft.Padding.all(12),
        content=ft.Column(
            [
                ft.Row(
                    [
                        ft.Text("Тесты", size=20, weight=ft.FontWeight.BOLD, expand=True),
                        ft.IconButton(ft.Icons.ADD, tooltip="Добавить тест", on_click=add_test),
                    ],
                    vertical_alignment=ft.CrossAxisAlignment.CENTER,
                ),
                ft.Divider(height=1),
                tests_list,
                ft.Divider(height=1),
                ft.TextButton(
                    "Открыть папку output",
                    icon=ft.Icons.FOLDER_OPEN,
                    on_click=open_output,
                ),
            ],
            spacing=10,
            expand=True,
        ),
    )

    rebuild_sidebar()
    rebuild_content()

    page.add(
        ft.Row(
            [
                sidebar,
                ft.VerticalDivider(width=1),
                ft.Container(content, expand=True, padding=ft.Padding.all(24)),
            ],
            expand=True,
            spacing=0,
            vertical_alignment=ft.CrossAxisAlignment.STRETCH,
        )
    )


if __name__ == "__main__":
    ft.run(main)
