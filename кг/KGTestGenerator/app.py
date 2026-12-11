import os
import uuid

import flet as ft

from test_renderer import render_test_png

OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "output")


def main(page: ft.Page):
    page.title = "Генератор тестов"
    page.theme_mode = ft.ThemeMode.LIGHT
    page.scroll = ft.ScrollMode.AUTO
    page.window_width = 1100
    page.window_height = 800

    title_field = ft.TextField(label="Название теста", hint_text="Контрольная работа №1")
    subject_field = ft.TextField(label="Предмет")
    class_field = ft.TextField(label="Класс", width=140)
    variants_field = ft.TextField(label="Количество вариантов", value="4", keyboard_type=ft.KeyboardType.NUMBER, width=200)
    a4_switch = ft.Switch(label="Формат A4", value=True)

    questions_box = ft.TextField(
        label="Вопросы (каждый с новой строки)",
        multiline=True,
        min_lines=10,
        max_lines=20,
        expand=True,
    )

    log = ft.Text(value="", size=13, color=ft.Colors.GREY_700)
    image_row = ft.Row(wrap=True, spacing=16, run_spacing=16)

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

    def gen(e: ft.ControlEvent):
        title = (title_field.value or "").strip()
        subject = (subject_field.value or "").strip()
        class_name = (class_field.value or "").strip()
        try:
            n_variants = int((variants_field.value or "").strip())
            if n_variants < 1:
                raise ValueError
        except ValueError:
            log.value = "Укажите корректное число вариантов (не меньше 1)."
            log.color = ft.Colors.RED
            page.update()
            return

        questions = [q.strip() for q in (questions_box.value or "").splitlines() if q.strip()]
        if not questions:
            log.value = "Добавьте хотя бы один вопрос."
            log.color = ft.Colors.RED
            page.update()
            return

        os.makedirs(OUT_DIR, exist_ok=True)
        generated = []
        image_row.controls.clear()
        for i in range(1, n_variants + 1):
            name = f"тест_{title or 'вариант'}_вариант{i}.png"
            name = "".join(c if c not in '\\/:*?"<>|"' else "_" for c in name)
            path = os.path.join(OUT_DIR, name)
            render_test_png(
                path,
                title=title or "Тест",
                subject=subject,
                class_name=class_name,
                variant=i,
                questions=questions,
                a4=a4_switch.value,
            )
            generated.append(path)
            image_row.controls.append(build_preview(path, name))

        log.value = f"Готово: {len(generated)} файл(ов) сохранены в\n{OUT_DIR}"
        log.color = ft.Colors.GREEN
        page.update()

    page.add(
        ft.Row(
            [
                ft.Column(
                    [
                        ft.Text("Шаблон теста", size=20, weight=ft.FontWeight.BOLD),
                        title_field,
                        ft.Row([subject_field, class_field]),
                        ft.Row([variants_field, a4_switch], vertical_alignment=ft.CrossAxisAlignment.CENTER),
                        questions_box,
                        ft.FilledButton("Сгенерировать", on_click=gen),
                        log,
                    ],
                    expand=True,
                    spacing=14,
                ),
                ft.VerticalDivider(width=1),
                ft.Column(
                    [
                        ft.Text("Предпросмотр", size=20, weight=ft.FontWeight.BOLD),
                        ft.Container(image_row, expand=True),
                    ],
                    expand=True,
                    spacing=14,
                ),
            ],
            expand=True,
            vertical_alignment=ft.CrossAxisAlignment.START,
        )
    )


if __name__ == "__main__":
    ft.run(main)