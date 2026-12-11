import os
from PIL import Image, ImageDraw, ImageFont

A4_MARGIN = 48
HEADER_SPACE = 130
FOOTER_SPACE = 60


def _font(size: int, bold: bool = False) -> ImageFont.FreeTypeFont:
    candidates_bold = [
        "C:/Windows/Fonts/arialbd.ttf",
        "C:/Windows/Fonts/timesbd.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    ]
    candidates_regular = [
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/times.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    ]
    for path in (candidates_bold if bold else candidates_regular):
        if os.path.exists(path):
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def wrap_text(draw: ImageDraw.ImageDraw, text: str, font, max_width: int) -> list[str]:
    lines: list[str] = []
    for para in text.split("\n"):
        words = para.split(" ")
        current = ""
        for word in words:
            trial = (current + " " + word).strip()
            if draw.textlength(trial, font=font) <= max_width:
                current = trial
            else:
                if current:
                    lines.append(current)
                current = word
        if current:
            lines.append(current)
    return lines or [""]


def render_test_png(output_path: str, *, title: str, subject: str, class_name: str,
                    variant: int, questions: list[str], a4: bool = False) -> str:
    if a4:
        width, height = 1240, 1754
    else:
        width, height = 1240, 1600

    img = Image.new("RGB", (width, height), "white")
    draw = ImageDraw.Draw(img)

    font_title = _font(34, bold=True)
    font_sub = _font(24)
    font_q = _font(22)

    y = A4_MARGIN
    margin = A4_MARGIN

    title_w = draw.textlength(title, font=font_title)
    draw.text(((width - title_w) / 2, y), title, fill="black", font=font_title)
    y += 46
    line = f"Предмет: {subject or '____________'}    Класс: {class_name or '___'}    Вариант {variant}"
    line_w = draw.textlength(line, font=font_sub)
    draw.text(((width - line_w) / 2, y), line, fill="black", font=font_sub)
    y += 40
    draw.text((width // 2, y), "Ф.И.О. ______________________________  Дата: __________",
              fill="black", font=font_sub, anchor="ma")
    y += 22
    draw.line([(margin + 20, y), (width - margin - 20, y)], fill="black", width=2)
    y += 30

    for idx, q in enumerate(questions, start=1):
        q_lines = wrap_text(draw, q, font_q, width - 2 * margin - 40)
        for ql in q_lines:
            if y > height - FOOTER_SPACE:
                break
            draw.text((margin + 20, y), ql, fill="black", font=font_q)
            y += 34
        y += 12

    draw.text((width // 2, height - 40), "Конец теста",
              fill=(120, 120, 120), font=_font(18), anchor="ma")

    os.makedirs(os.path.dirname(output_path) or ".", exist_ok=True)
    img.save(output_path, "PNG")
    return output_path