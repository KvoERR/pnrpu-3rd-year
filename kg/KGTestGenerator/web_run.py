import flet as ft
import app


def main(page: ft.Page):
    app.main(page)


if __name__ == "__main__":
    ft.run(main, view=ft.AppView.FLET_APP_WEB, host="127.0.0.1", port=8550)