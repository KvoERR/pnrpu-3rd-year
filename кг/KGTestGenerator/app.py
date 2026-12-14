import os

import flet as ft

from test_renderer import render_test_png
import storage

OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "output")


def main(page: ft.Page):
    page.title = "Генератор тестов"
    page.theme_mode = ft.ThemeMode.LIGHT
    page.scroll = ft.ScrollMode.AUTO
    page.window_width = 1180
    page.window_height = 820

    tests: list[dict] = storage.load_tests()
    current_id: int | None = None

    # ---- controls ----
    test_list = ft.Column(spacing=6, scroll=ft.ScrollMode.AUTO, expand=True)

    title_field = ft.TextField(label="Название теста", expand=True)
    subject_field = ft.TextField(label="Предмет", expand=True)
    class_field = ft.TextField(label="Класс", width=120)
    a4_switch = ft.Switch(label="Формат A4", value=True)

    variants_container = ft.Column(spacing=8)
    log = ft.Text(value="", size=13, color=ft.Colors.GREY_700)
    image_row = ft.Row(wrap=True, spacing=16, run_spacing=16)
    editor_column = ft.Column(expand=True, spacing=12, scroll=ft.ScrollMode.AUTO)

    def current_test():
        for t in tests:
            if t.get("id") == current_id:
                return t
        return None

    def build_preview(path: str, name: str):
        src = path.replace("\\", "/")
        if not src.startswith("file://"):
            src = "file:///" + src
        return ft.Column(
            [
                ft.Image(src=src, width=220, fit=ft.BoxFit.CONTAIN),
                ft.Text(name, size=12, text_align=ft.TextAlign.CENTER),
            ],
            spacing=6,
            alignment=ft.MainAxisAlignment.START,
        )

    def refresh_test_list():
        test_list.controls.clear()
        for t in tests:
            selected = t.get("id") == current_id
            test_list.controls.append(
                ft.ListTile(
                    title=ft.Text(t.get("title") or "Без названия"),
                    subtitle=ft.Text(f"{len(t.get('variants', []))} вариант(ов)"),
                    selected=selected,
                    selected_tile_color=ft.Colors.PRIMARY_CONTAINER,
                    on_click=lambda _, tid=t.get("id"): select_test(tid),
                )
            )
        page.update()

    def select_test(tid: int):
        nonlocal current_id
        current_id = tid
        load_editor(current_test())
        refresh_test_list()

    def variant_editor(test: dict, v: dict, idx: int) -> ft.Control:
        label_field = ft.TextField(value=v.get("label", "Вариант"), expand=True)
        q_box = ft.TextField(
            value="\n".join(v.get("questions", [])),
            label="Вопросы (каждый с новой строки)",
            multiline=True,
            min_lines=8,
            max_lines=18,
            expand=True,
        )

        def on_change(_):
            v["label"] = label_field.value or "Вариант"
            v["questions"] = [q.strip() for q in (q_box.value or "").splitlines() if q.strip()]

        label_field.on_change = on_change
        q_box.on_change = on_change
        return ft.Container(
            ft.Column(
                [
                    ft.Row(
                        [
                            ft.Icon(ft.Icons.ASSIGNMENT, size=18, color=ft.Colors.PRIMARY),
                            ft.Text(f"Вариант {idx + 1}", size=15, weight=ft.FontWeight.BOLD),
                        ],
                        spacing=6,
                    ),
                    ft.Row([label_field]),
                    q_box,
                ],
                spacing=8,
            ),
            padding=12,
            border=ft.Border.all(1, ft.Colors.PRIMARY),
            border_radius=8,
        )

    def rebuild_variants():
        test = current_test()
        if not test:
            return
        variants = test.get("variants", [])
        variants_container.controls.clear()
        for i, v in enumerate(variants):
            variants_container.controls.append(variant_editor(test, v, i))

    def load_editor(test):
        if not test:
            return
        title_field.value = test.get("title", "")
        subject_field.value = test.get("subject", "")
        class_field.value = test.get("class_name", "")
        a4_switch.value = test.get("a4", True)
        image_row.controls.clear()
        log.value = ""
        rebuild_variants()
        page.update()

    def add_variant(e):
        test = current_test()
        if not test:
            return
        n = len(test.get("variants", [])) + 1
        test.setdefault("variants", []).append({"label": f"Вариант {n}", "questions": []})
        save()
        rebuild_variants()

    def remove_variant(e):
        test = current_test()
        if not test or len(test.get("variants", [])) <= 1:
            log.value = "Должен остаться хотя бы один вариант."
            log.color = ft.Colors.ORANGE
            page.update()
            return
        test["variants"].pop()
        save()
        rebuild_variants()

    def save_test(e):
        test = current_test()
        if not test:
            return
        test["title"] = (title_field.value or "").strip() or "Без названия"
        test["subject"] = (subject_field.value or "").strip()
        test["class_name"] = (class_field.value or "").strip()
        test["a4"] = a4_switch.value
        save()
        refresh_test_list()
        log.value = "Сохранено."
        log.color = ft.Colors.GREEN
        page.update()

    def save():
        storage.save_tests(tests)

    def new_test(e):
        nonlocal current_id
        t = storage.new_test()
        tests.append(t)
        current_id = t["id"]
        load_editor(t)
        refresh_test_list()
        image_row.controls.clear()
        log.value = ""

    def delete_test(e):
        nonlocal current_id
        test = current_test()
        if not test:
            return
        tests.remove(test)
        current_id = tests[0]["id"] if tests else None
        if current_id is not None:
            load_editor(current_test())
        else:
            title_field.value = ""
            subject_field.value = ""
            class_field.value = ""
            variants_container.controls.clear()
            image_row.controls.clear()
            log.value = ""
        save()
        refresh_test_list()
        log.value = "Тест удалён."

    def generate(e):
        test = current_test()
        if not test:
            log.value = "Сначала выберите или создайте тест."
            log.color = ft.Colors.RED
            page.update()
            return
        os.makedirs(OUT_DIR, exist_ok=True)
        image_row.controls.clear()
        generated = []
        for i, v in enumerate(test.get("variants", []), start=1):
            questions = [q.strip() for q in (v.get("questions") or []) if q.strip()]
            label = v.get("label") or f"Вариант {i}"
            safe_title = "".join(c if c not in '\\/:*?"<>|"' else "_" for c in (test.get("title") or "тест"))
            suffix = "".join(c if c not in '\\/:*?"<>|"' else "_" for c in label)
            name = f"{safe_title}_{suffix}.png"
            path = os.path.join(OUT_DIR, name)
            render_test_png(
                path,
                title=test.get("title") or "Тест",
                subject=test.get("subject", ""),
                class_name=test.get("class_name", ""),
                variant=i,
                questions=questions or [f"(нет вопросов в {label})"],
                a4=test.get("a4", True),
            )
            generated.append(path)
            image_row.controls.append(build_preview(path, name))
        log.value = f"Готово: {len(generated)} файл(ов) → {OUT_DIR}"
        log.color = ft.Colors.GREEN
        page.update()

    # ---- layout ----
    editor_column.controls.extend(
        [
            ft.Row([title_field]),
            ft.Row([subject_field, class_field, a4_switch], vertical_alignment=ft.CrossAxisAlignment.CENTER),
            ft.Row(
                [
                    ft.FilledButton("Сохранить", on_click=save_test),
                    ft.OutlinedButton("Добавить вариант", on_click=add_variant),
                    ft.OutlinedButton("Удалить вариант", on_click=remove_variant),
                    ft.Row(expand=True),
                    ft.FilledButton("Сгенерировать картинки", on_click=generate),
                ],
                wrap=True,
                spacing=8,
            ),
            variants_container,
            log,
            image_row,
        ]
    )

    page.add(
        ft.Row(
            [
                ft.Container(
                    ft.Column(
                        [
                            ft.Text("Тесты", size=20, weight=ft.FontWeight.BOLD),
                            ft.FilledButton("+ Новый тест", on_click=new_test),
                            test_list,
                        ],
                        spacing=10,
                    ),
                    width=280,
                    padding=12,
                    border=ft.Border.all(1, ft.Colors.OUTLINE_VARIANT),
                    border_radius=10,
                ),
                editor_column,
            ],
            expand=True,
            vertical_alignment=ft.CrossAxisAlignment.START,
        )
    )

    # load first
    if tests:
        select_test(tests[0]["id"])
    else:
        t = storage.new_test()
        tests.append(t)
        current_id = t["id"]
        load_editor(t)
    refresh_test_list()


if __name__ == "__main__":
    ft.run(main)