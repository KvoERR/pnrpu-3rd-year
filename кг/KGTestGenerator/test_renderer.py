import os
from PIL import Image, ImageDraw, ImageFont

DPI = 300
PX_PER_MM = DPI / 25.4

TAPE_HEIGHT = round(57 * PX_PER_MM)
COLUMN_WIDTH = round(60 * PX_PER_MM)
COLUMN_GAP = round(6 * PX_PER_MM)
TAPE_MARGIN = 16
SIDE_MARGIN = 18
QUESTION_FONT = 44
QUESTION_STEP = 54
TITLE_FONT = 50
TITLE_STEP = 62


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


def load_picture(path: str, max_width: int, max_height: int) -> Image.Image | None:
    try:
        src = Image.open(path)
        src.load()
    except (OSError, ValueError):
        return None
    width, height = src.size
    if width <= 0 or height <= 0:
        return None
    scale = min(1.0, max_width / width, max_height / height)
    size = (max(1, round(width * scale)), max(1, round(height * scale)))
    if size != (width, height):
        src = src.resize(size, Image.Resampling.LANCZOS)
    if src.mode in ("RGBA", "LA", "P"):
        src = src.convert("RGBA")
        canvas = Image.new("RGB", size, "white")
        canvas.paste(src, mask=src.split()[-1])
        return canvas
    return src.convert("RGB")


def render_test_png(output_path: str, *, title: str, questions: list[str],
                    picture: str | None = None) -> str:
    height = TAPE_HEIGHT
    bottom = height - TAPE_MARGIN
    text_width = COLUMN_WIDTH - 2 * SIDE_MARGIN

    font_title = _font(TITLE_FONT, bold=True)
    font_q = _font(QUESTION_FONT)

    probe = ImageDraw.Draw(Image.new("RGB", (10, 10), "white"))
    title_lines = wrap_text(probe, title, font_title, text_width)
    blocks = [wrap_text(probe, q, font_q, text_width) for q in questions]

    pic = None
    if picture and os.path.exists(picture):
        pic = load_picture(picture, text_width, 10**6)

    plan = []
    x, y = SIDE_MARGIN, TAPE_MARGIN
    last_column_x = x

    def new_column():
        nonlocal x, y
        x += COLUMN_WIDTH + COLUMN_GAP
        y = TAPE_MARGIN

    for line in title_lines:
        if y + TITLE_STEP > bottom:
            new_column()
        line_w = probe.textlength(line, font=font_title)
        plan.append(("title", x + (COLUMN_WIDTH - line_w) / 2, y, line))
        last_column_x = x
        y += TITLE_STEP
    y += 20

    for block in blocks:
        for line in block:
            if y + QUESTION_STEP > bottom:
                new_column()
            plan.append(("q", x, y, line))
            last_column_x = x
            y += QUESTION_STEP
        y += 10

    if pic is not None:
        if pic.height > bottom - y:
            if y > TAPE_MARGIN:
                new_column()
            pic = load_picture(picture, text_width, bottom - TAPE_MARGIN)
            y = TAPE_MARGIN
        if pic is not None:
            pic_y = y
            if y == TAPE_MARGIN:
                pic_y = TAPE_MARGIN + (bottom - TAPE_MARGIN - pic.height) // 2
            plan.append(("pic", x + (COLUMN_WIDTH - pic.width) / 2, pic_y, pic))
            last_column_x = x

    width = last_column_x + COLUMN_WIDTH + SIDE_MARGIN

    img = Image.new("RGB", (width, height), "white")
    draw = ImageDraw.Draw(img)
    for kind, px, py, payload in plan:
        if kind == "title":
            draw.text((px, py), payload, fill="black", font=font_title)
        elif kind == "q":
            draw.text((px, py), payload, fill="black", font=font_q)
        else:
            img.paste(payload, (round(px), round(py)))

    img = img.transpose(Image.Transpose.ROTATE_270)

    os.makedirs(os.path.dirname(output_path) or ".", exist_ok=True)
    img.save(output_path, "PNG")
    return output_path
