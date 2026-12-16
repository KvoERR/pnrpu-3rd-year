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
    scale = min(max_width / width, max_height / height)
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
                    pictures: list[str] | None = None,
                    picture: str | None = None) -> str:
    height = TAPE_HEIGHT
    bottom = height - TAPE_MARGIN
    text_width = COLUMN_WIDTH - 2 * SIDE_MARGIN
    caption_gap = 6
    caption_step = 46 + 8

    font_title = _font(TITLE_FONT, bold=True)
    font_q = _font(QUESTION_FONT)
    font_caption = _font(QUESTION_FONT - 8, bold=True)

    pic_paths = list(pictures or [])
    if picture:
        pic_paths.insert(0, picture)
    pic_paths = [p for p in pic_paths if p]

    probe = ImageDraw.Draw(Image.new("RGB", (10, 10), "white"))
    title_lines = wrap_text(probe, title, font_title, text_width)
    blocks = [wrap_text(probe, q, font_q, text_width) for q in questions]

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

    figure_no = 0
    max_pic_h = bottom - TAPE_MARGIN - caption_gap - caption_step
    for path in pic_paths:
        if not os.path.exists(path):
            continue
        pic = load_picture(path, text_width, max_pic_h)
        if pic is None:
            continue
        needed = pic.height + caption_gap + caption_step
        if y + needed > bottom and y > TAPE_MARGIN:
            new_column()
        figure_no += 1
        pic_x = x + (COLUMN_WIDTH - pic.width) / 2
        plan.append(("pic", pic_x, y, pic))
        y += pic.height + caption_gap
        caption = f"Рисунок {figure_no}"
        cap_w = probe.textlength(caption, font=font_caption)
        plan.append(("caption", x + (COLUMN_WIDTH - cap_w) / 2, y, caption))
        y += caption_step
        last_column_x = x

    width = last_column_x + COLUMN_WIDTH + SIDE_MARGIN

    img = Image.new("RGB", (width, height), "white")
    draw = ImageDraw.Draw(img)
    for kind, px, py, payload in plan:
        if kind == "title":
            draw.text((px, py), payload, fill="black", font=font_title)
        elif kind == "q":
            draw.text((px, py), payload, fill="black", font=font_q)
        elif kind == "caption":
            draw.text((px, py), payload, fill="black", font=font_caption)
        else:
            img.paste(payload, (round(px), round(py)))

    img = img.transpose(Image.Transpose.ROTATE_270)

    os.makedirs(os.path.dirname(output_path) or ".", exist_ok=True)
    img.save(output_path, "PNG")
    return output_path
